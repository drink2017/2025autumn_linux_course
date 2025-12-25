#include "CachedFile.h"
#include <iostream>

CachedFile::CachedFile(const std::string& filename)
    : filename_(filename), cacheValid_(false), isOpen_(false), currentPos_(0) {}

CachedFile::~CachedFile() {
    close();
}

bool CachedFile::open(std::ios::openmode mode) {
    if (isOpen_) {
        fileStream_.close();
    }
    fileStream_.open(filename_, mode);
    isOpen_ = fileStream_.is_open();
    currentPos_ = 0;
    return isOpen_;
}

void CachedFile::close() {
    if (isOpen_) {
        fileStream_.close();
        isOpen_ = false;
    }
}

bool CachedFile::lseek(std::streamoff offset, std::ios::seekdir way) {
    if (!isOpen_) return false;

    // 获取文件长度
    fileStream_.seekg(0, std::ios::end);
    std::streamoff fileSize = fileStream_.tellg();

    // 计算目标位置
    std::streamoff targetPos = offset;
    if (way == std::ios::end) targetPos = fileSize + offset;
    if (way == std::ios::cur) {
        std::streamoff curPos = fileStream_.tellg();
        targetPos = curPos + offset;
    }

    // 检查越界
    if (targetPos < 0 || targetPos > fileSize) return false;

    fileStream_.seekg(offset, way);
    fileStream_.seekp(offset, way);
    if (fileStream_.fail()) return false;
    currentPos_ = fileStream_.tellg();
    return true;
}

const std::vector<char>& CachedFile::read() {
    if (!cacheValid_) {
        if (!isOpen_) {
            open(std::ios::in | std::ios::binary);
        }
        if (isOpen_) {
            fileStream_.seekg(0, std::ios::end);
            std::streamsize size = fileStream_.tellg();
            fileStream_.seekg(0, std::ios::beg);

            cache_.resize(size);
            if (size > 0) {
                fileStream_.read(cache_.data(), size);
            }
            cacheValid_ = true;
        } else {
            cache_.clear();
        }
    }
    return cache_;
}

void CachedFile::write(const std::vector<char>& data) {
    cache_ = data;
    cacheValid_ = true;

    if (isOpen_) {
        fileStream_.close();
        isOpen_ = false;
    }
    open(std::ios::out | std::ios::binary | std::ios::trunc);

    if (isOpen_) {
        fileStream_.write(data.data(), data.size());
        fileStream_.flush();
    }
}

void CachedFile::clearCache() {
    cache_.clear();
    cacheValid_ = false;
}