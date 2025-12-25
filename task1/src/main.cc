#include "CachedFile.h"
#include <iostream>
#include <vector>
#include <cassert>
#include <cstring>

int main() {
    const std::string testFile = "test_cache.bin";
    std::vector<char> testData = {'H', 'e', 'l', 'l', 'o', '!', '\n'};

    // 写入数据
    CachedFile file(testFile);
    file.write(testData);
    file.close();

    // 读取数据
    CachedFile file2(testFile);
    const std::vector<char>& readData = file2.read();
    assert(readData == testData);
    std::cout << "Read data: " << std::string(readData.begin(), readData.end());

    // 测试缓存有效性
    file2.clearCache();
    assert(file2.read() == testData);

    // 测试定位
    file2.lseek(0, std::ios::beg);
    file2.close();

    // 清理测试文件
    std::remove(testFile.c_str());

    std::cout << "All CachedFile tests passed!" << std::endl;
    return 0;
}