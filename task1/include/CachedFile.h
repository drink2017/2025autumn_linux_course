// CachedFile.h
#pragma once
#include <string>
#include <vector>
#include <fstream>

class CachedFile {
public:
    CachedFile(const std::string& filename);
    ~CachedFile();

    // 打开文件
    bool open(std::ios::openmode mode = std::ios::in | std::ios::out | std::ios::binary);

    // 关闭文件
    void close();

    // 文件定位
    bool lseek(std::streamoff offset, std::ios::seekdir way);

    // 读取整个文件内容到缓存，并返回缓存内容
    const std::vector<char>& read();

    // 写入数据到文件，并更新缓存
    void write(const std::vector<char>& data);

    // 清空缓存
    void clearCache();

private:
    std::string filename_;
    std::vector<char> cache_;
    bool cacheValid_;

    std::fstream fileStream_;
    bool isOpen_ = false;
    std::streampos currentPos_ = 0;
};