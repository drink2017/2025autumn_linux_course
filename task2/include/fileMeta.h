#pragma once
#include <string>
#include <sys/stat.h>

// 文件信息类
class FileInfo {
public:
    std::string name;
    struct stat fileStat;
    FileInfo(const std::string& filename, const struct stat& statInfo);
};

// 获取文件类型字符
char getFileType(mode_t mode);

// 获取权限字符串
std::string getPermissionString(mode_t mode);

// 获取用户名
std::string getUserName(uid_t uid);

// 获取组名
std::string getGroupName(gid_t gid);

// 格式化时间
std::string formatTime(time_t timeval);

// 显示文件信息
void displayFileInfo(const FileInfo& fileInfo, bool showDetails = true);

// 列出目录内容
void listDirectory(const std::string& dirPath);

// 处理单个文件
void processFile(const std::string& filename);