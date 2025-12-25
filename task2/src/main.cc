#include <fileMeta.h>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc == 1) {
        // 没有参数，列出当前目录
        listDirectory(".");
    } else if (argc == 2) {
        std::string path = argv[1];
        struct stat pathStat;
        
        if (stat(path.c_str(), &pathStat) == 0) {
            if (S_ISDIR(pathStat.st_mode)) {
                // 参数是目录
                listDirectory(path);
            } else {
                // 参数是文件
                processFile(path);
            }
        } else {
            std::cerr << "无法访问路径: " << path << std::endl;
            return 1;
        }
    } else {
        // 多个参数，分别处理每个文件/目录
        for (int i = 1; i < argc; i++) {
            std::string path = argv[i];
            struct stat pathStat;
            
            if (stat(path.c_str(), &pathStat) == 0) {
                if (S_ISDIR(pathStat.st_mode)) {
                    std::cout << path << ":" << std::endl;
                    listDirectory(path);
                    if (i < argc - 1) std::cout << std::endl;
                } else {
                    processFile(path);
                }
            } else {
                std::cerr << "无法访问路径: " << path << std::endl;
            }
        }
    }
    
    return 0;
}