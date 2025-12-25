#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <future>
#include <algorithm>
#include <fstream>
#include <memory>
#include <filesystem>
#include <string>
#include <sstream>
#include <cstdint>
#include <random>

namespace fs = std::filesystem;

// 配置参数
const size_t MAX_MEMORY_USAGE = 64 * 1024 * 1024; // 64MB
const size_t BUFFER_SIZE = 4 * 1024 * 1024; // 4MB缓冲区
const size_t NUM_THREADS = std::thread::hardware_concurrency();
const size_t NUMBERS_PER_CHUNK = MAX_MEMORY_USAGE / (NUM_THREADS * sizeof(int64_t));

class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads) : stop(false) {
        for (size_t i = 0; i < num_threads; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->condition.wait(lock, [this] {
                            return this->stop || !this->tasks.empty();
                        });
                        if (this->stop && this->tasks.empty())
                            return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }
                    task();
                }
            });
        }
    }

    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args) 
        -> std::future<typename std::result_of<F(Args...)>::type> {
        // 推导任务返回类型
        using return_type = typename std::result_of<F(Args...)>::type;
        
        // 将任务和参数绑定，封装为 packaged_task，便于异步获取结果
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
            
        // 获取 future，用于主线程等待任务结果
        std::future<return_type> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            // 如果线程池已停止，抛出异常
            if(stop)
                throw std::runtime_error("enqueue on stopped ThreadPool");
            // 将任务加入队列，任务实际是一个可调用对象
            tasks.emplace([task](){ (*task)(); });
        }
        // 通知一个工作线程有新任务
        condition.notify_one();
        return res;
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread &worker : workers)
            worker.join();
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};

class ExternalSorter {
public:
    ExternalSorter(const std::string& input_dir, const std::string& output_file)
        : input_directory(input_dir), output_file(output_file), 
          thread_pool(NUM_THREADS), temp_file_counter(0) {}
    
    // 主排序函数
    void sort() {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        std::cout << "Starting external sort with " << NUM_THREADS << " threads" << std::endl;
        std::cout << "Memory limit: " << MAX_MEMORY_USAGE / (1024 * 1024) << "MB" << std::endl;
        std::cout << "Chunk size: " << NUMBERS_PER_CHUNK << " numbers per chunk" << std::endl;
        
        // 阶段1: 读取输入文件并生成排序后的临时文件
        auto temp_files = phase1_sort_chunks();
        std::cout << "Phase 1 completed: generated " << temp_files.size() << " sorted chunks" << std::endl;
        
        // 阶段2: 多路归并临时文件
        phase2_merge_chunks(temp_files);
        
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        std::cout << "Sort completed in " << duration.count() << " ms" << std::endl;
        
        // 清理临时文件
        cleanup_temp_files(temp_files);
    }

private:
    std::string input_directory;
    std::string output_file;
    ThreadPool thread_pool;
    std::atomic<size_t> temp_file_counter;
    std::mutex file_mutex;
    
    // 阶段1: 排序数据块并写入临时文件
    std::vector<std::string> phase1_sort_chunks() {
        std::vector<std::string> temp_files;
        std::vector<std::future<std::vector<std::string>>> futures;
        
        // 遍历输入目录中的所有文件
        for (const auto& entry : fs::directory_iterator(input_directory)) {
            if (entry.is_regular_file()) {
                futures.push_back(
                    thread_pool.enqueue([this, file_path = entry.path().string()]() {
                        return process_input_file(file_path);
                    })
                );
            }
        }
        
        // 收集所有临时文件
        for (auto& future : futures) {
            auto files = future.get();
            temp_files.insert(temp_files.end(), files.begin(), files.end());
        }
        
        return temp_files;
    }
    
    // 处理单个输入文件，生成排序后的临时文件
    std::vector<std::string> process_input_file(const std::string& file_path) {
        std::vector<std::string> generated_files;
        std::ifstream file(file_path, std::ios::binary);
        
        if (!file.is_open()) {
            std::cerr << "Failed to open input file: " << file_path << std::endl;
            return generated_files;
        }
        
        std::vector<int64_t> buffer;
        buffer.reserve(NUMBERS_PER_CHUNK);
        
        int64_t number;
        while (file.read(reinterpret_cast<char*>(&number), sizeof(int64_t))) {
            buffer.push_back(number);
            
            if (buffer.size() >= NUMBERS_PER_CHUNK) {
                // 排序并写入临时文件
                auto temp_file = sort_and_save_chunk(buffer);
                generated_files.push_back(temp_file);
                buffer.clear();
                buffer.reserve(NUMBERS_PER_CHUNK);
            }
        }
        
        // 处理剩余数据
        if (!buffer.empty()) {
            auto temp_file = sort_and_save_chunk(buffer);
            generated_files.push_back(temp_file);
        }
        
        file.close();
        std::cout << "Processed file: " << file_path << " -> " << generated_files.size() << " chunks" << std::endl;
        return generated_files;
    }
    
    // 排序数据块并保存到临时文件
    std::string sort_and_save_chunk(std::vector<int64_t>& chunk) {
        // 排序
        std::sort(chunk.begin(), chunk.end());
        
        // 生成临时文件名
        std::string temp_filename = "temp_chunk_" + std::to_string(temp_file_counter++) + ".bin";
        
        // 写入临时文件
        std::ofstream temp_file(temp_filename, std::ios::binary);
        if (!temp_file.is_open()) {
            throw std::runtime_error("Failed to create temp file: " + temp_filename);
        }
        
        temp_file.write(reinterpret_cast<const char*>(chunk.data()), 
                       chunk.size() * sizeof(int64_t));
        temp_file.close();
        
        return temp_filename;
    }
    
    // 阶段2: 多路归并临时文件
    void phase2_merge_chunks(const std::vector<std::string>& temp_files) {
        if (temp_files.empty()) return;
        
        std::vector<std::string> current_files = temp_files;
        std::vector<std::string> next_merge_files;
        int merge_round = 0;
        
        while (current_files.size() > 1) {
            std::cout << "Merge round " << ++merge_round << ": " << current_files.size() << " files" << std::endl;
            
            std::vector<std::future<std::string>> merge_futures;
            
            // 分组归并文件
            for (size_t i = 0; i < current_files.size(); i += 2) {
                if (i + 1 < current_files.size()) {
                    // 合并两个文件
                    merge_futures.push_back(
                        thread_pool.enqueue([this, file1 = current_files[i], file2 = current_files[i+1]]() {
                            return merge_two_files(file1, file2);
                        })
                    );
                } else {
                    // 单个文件直接移动到下一轮
                    std::string new_name = "temp_merge_" + std::to_string(temp_file_counter++) + ".bin";
                    fs::copy_file(current_files[i], new_name);
                    next_merge_files.push_back(new_name);
                }
            }
            
            // 收集合并结果
            for (auto& future : merge_futures) {
                next_merge_files.push_back(future.get());
            }
            
            current_files = std::move(next_merge_files);
            next_merge_files.clear();
        }
        
        // 重命名最终文件为输出文件
        if (!current_files.empty()) {
            fs::rename(current_files[0], output_file);
            std::cout << "Final output written to: " << output_file << std::endl;
        }
    }
    
    // 合并两个有序文件
    std::string merge_two_files(const std::string& file1, const std::string& file2) {
        std::ifstream in1(file1, std::ios::binary);
        std::ifstream in2(file2, std::ios::binary);
        
        if (!in1.is_open() || !in2.is_open()) {
            throw std::runtime_error("Failed to open files for merging");
        }
        
        std::string output_file = "temp_merge_" + std::to_string(temp_file_counter++) + ".bin";
        std::ofstream out(output_file, std::ios::binary);
        
        int64_t num1, num2;
        bool has_num1 = static_cast<bool>(in1.read(reinterpret_cast<char*>(&num1), sizeof(int64_t)));
        bool has_num2 = static_cast<bool>(in2.read(reinterpret_cast<char*>(&num2), sizeof(int64_t)));
        
        while (has_num1 && has_num2) {
            if (num1 <= num2) {
                out.write(reinterpret_cast<const char*>(&num1), sizeof(int64_t));
                has_num1 = static_cast<bool>(in1.read(reinterpret_cast<char*>(&num1), sizeof(int64_t)));
            } else {
                out.write(reinterpret_cast<const char*>(&num2), sizeof(int64_t));
                has_num2 = static_cast<bool>(in2.read(reinterpret_cast<char*>(&num2), sizeof(int64_t)));
            }
        }
        
        // 处理剩余数据
        while (has_num1) {
            out.write(reinterpret_cast<const char*>(&num1), sizeof(int64_t));
            has_num1 = static_cast<bool>(in1.read(reinterpret_cast<char*>(&num1), sizeof(int64_t)));
        }
        
        while (has_num2) {
            out.write(reinterpret_cast<const char*>(&num2), sizeof(int64_t));
            has_num2 = static_cast<bool>(in2.read(reinterpret_cast<char*>(&num2), sizeof(int64_t)));
        }
        
        in1.close();
        in2.close();
        out.close();
        
        // 删除输入临时文件
        fs::remove(file1);
        fs::remove(file2);
        
        return output_file;
    }
    
    // 清理临时文件
    void cleanup_temp_files(const std::vector<std::string>& temp_files) {
        for (const auto& file : temp_files) {
            if (fs::exists(file) && file != output_file) {
                try {
                    fs::remove(file);
                } catch (...) {
                    // 忽略删除错误
                }
            }
        }
    }
};

// 工具函数：生成测试数据
void generate_test_data(const std::string& output_dir, size_t num_files, size_t min_numbers, size_t max_numbers) {
    fs::create_directories(output_dir);

    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<int64_t> dis(
        std::numeric_limits<int64_t>::min(),
        std::numeric_limits<int64_t>::max()
    );
    std::uniform_int_distribution<size_t> size_dis(min_numbers, max_numbers);

    for (size_t i = 0; i < num_files; ++i) {
        size_t numbers_per_file = size_dis(gen); // 随机每个文件的大小
        std::string filename = output_dir + "/data_" + std::to_string(i) + ".bin";
        std::ofstream file(filename, std::ios::binary);

        if (!file.is_open()) {
            std::cerr << "Failed to create test file: " << filename << std::endl;
            continue;
        }

        for (size_t j = 0; j < numbers_per_file; ++j) {
            int64_t number = dis(gen);
            file.write(reinterpret_cast<const char*>(&number), sizeof(int64_t));
        }

        file.close();
        std::cout << "Generated test file: " << filename << " with " << numbers_per_file << " numbers" << std::endl;
    }
}

// 验证排序结果
bool verify_sorted_file(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for verification: " << filename << std::endl;
        return false;
    }
    
    int64_t prev, current;
    if (!file.read(reinterpret_cast<char*>(&prev), sizeof(int64_t))) {
        return true; // 空文件
    }
    
    while (file.read(reinterpret_cast<char*>(&current), sizeof(int64_t))) {
        if (current < prev) {
            std::cout << "Sort verification failed: " << prev << " > " << current << std::endl;
            return false;
        }
        prev = current;
    }
    
    file.close();
    std::cout << "Sort verification passed for: " << filename << std::endl;
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <input_directory> <output_file> [--generate-test-data]" << std::endl;
        std::cout << "Example: " << argv[0] << " ./input_data ./sorted_output.bin --generate-test-data" << std::endl;
        return 1;
    }
    
    std::string input_dir = argv[1];
    std::string output_file = argv[2];
    
    try {
        // 可选：生成测试数据
        if (argc > 3 && std::string(argv[3]) == "--generate-test-data") {
            std::cout << "Generating test data..." << std::endl;
            generate_test_data(input_dir, 16, 65536, 134217728); // 最少64KB，最大10GB
        }
        
        // 检查输入目录
        if (!fs::exists(input_dir) || !fs::is_directory(input_dir)) {
            std::cerr << "Input directory does not exist: " << input_dir << std::endl;
            return 1;
        }
        
        // 执行排序
        ExternalSorter sorter(input_dir, output_file);
        sorter.sort();
        
        // 验证结果
        std::cout << "Verifying sorted output..." << std::endl;
        if (verify_sorted_file(output_file)) {
            std::cout << "SUCCESS: Sorting completed and verified!" << std::endl;
        } else {
            std::cout << "ERROR: Sorting verification failed!" << std::endl;
            return 1;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}