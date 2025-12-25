#include <iostream>
#include <sys/stat.h>
#include <sys/types.h>
#include <pwd.h>
#include <grp.h>
#include <dirent.h>
#include <vector>
#include <iomanip>
#include <ctime>
#include <unistd.h>

class FileInfo {
public:
    std::string name;
    struct stat fileStat;
    
    FileInfo(const std::string& filename, const struct stat& statInfo) 
        : name(filename), fileStat(statInfo) {}
};

// 获取文件类型字符
char getFileType(mode_t mode) {
    if (S_ISREG(mode)) return '-';   // 普通文件
    if (S_ISDIR(mode)) return 'd';   // 目录
    if (S_ISCHR(mode)) return 'c';   // 字符设备
    if (S_ISBLK(mode)) return 'b';   // 块设备
    if (S_ISFIFO(mode)) return 'p';  // 管道
    if (S_ISLNK(mode)) return 'l';   // 符号链接
    if (S_ISSOCK(mode)) return 's';  // 套接字
    return '?';                      // 未知类型
}

// 获取权限字符串
std::string getPermissionString(mode_t mode) {
    std::string permissions(9, '-');
    
    // 用户权限
    permissions[0] = (mode & S_IRUSR) ? 'r' : '-';
    permissions[1] = (mode & S_IWUSR) ? 'w' : '-';
    permissions[2] = (mode & S_IXUSR) ? 'x' : '-';
    
    // 组权限
    permissions[3] = (mode & S_IRGRP) ? 'r' : '-';
    permissions[4] = (mode & S_IWGRP) ? 'w' : '-';
    permissions[5] = (mode & S_IXGRP) ? 'x' : '-';
    
    // 其他用户权限
    permissions[6] = (mode & S_IROTH) ? 'r' : '-';
    permissions[7] = (mode & S_IWOTH) ? 'w' : '-';
    permissions[8] = (mode & S_IXOTH) ? 'x' : '-';
    
    return permissions;
}

// 获取用户名
std::string getUserName(uid_t uid) {
    struct passwd* pw = getpwuid(uid);
    if (pw) {
        return std::string(pw->pw_name);
    }
    return std::to_string(uid);
}

// 获取组名
std::string getGroupName(gid_t gid) {
    struct group* gr = getgrgid(gid);
    if (gr) {
        return std::string(gr->gr_name);
    }
    return std::to_string(gid);
}

// 格式化时间
std::string formatTime(time_t timeval) {
    char buffer[80];
    struct tm* timeinfo = localtime(&timeval);
    strftime(buffer, sizeof(buffer), "%b %d %H:%M", timeinfo);
    return std::string(buffer);
}

// 显示文件信息
void displayFileInfo(const FileInfo& fileInfo, bool showDetails = true) {
    const struct stat& st = fileInfo.fileStat;
    
    if (showDetails) {
        // 文件类型
        std::cout << getFileType(st.st_mode);
        
        // 权限
        std::cout << getPermissionString(st.st_mode) << " ";
        
        // 硬链接数
        std::cout << std::setw(3) << st.st_nlink << " ";
        
        // 用户名和组名
        std::cout << std::setw(8) << std::left << getUserName(st.st_uid) << " ";
        std::cout << std::setw(8) << std::left << getGroupName(st.st_uid) << " ";
        
        // 文件大小
        std::cout << std::setw(8) << std::right << st.st_size << " ";

        // 修改时间
        std::cout << formatTime(st.st_mtime) << " ";
    }
    
    // 文件名
    std::cout << fileInfo.name;
    
    // 如果是符号链接，显示指向的目标
    if (S_ISLNK(st.st_mode)) {
        char linkTarget[1024];
        ssize_t len = readlink(fileInfo.name.c_str(), linkTarget, sizeof(linkTarget) - 1);
        if (len != -1) {
            linkTarget[len] = '\0';
            std::cout << " -> " << linkTarget;
        }
    }
    
    std::cout << std::endl;
}

// 列出目录内容
void listDirectory(const std::string& dirPath) {
    DIR* dir = opendir(dirPath.c_str());
    if (!dir) {
        std::cerr << "无法打开目录: " << dirPath << std::endl;
        return;
    }
    
    std::vector<FileInfo> files;
    struct dirent* entry;
    
    // 读取目录中的所有条目
    while ((entry = readdir(dir)) != nullptr) {
        // 跳过 . 和 .. 目录
        if (std::string(entry->d_name) == "." || std::string(entry->d_name) == "..") {
            continue;
        }
        
        std::string fullPath = dirPath + "/" + entry->d_name;
        struct stat fileStat;
        
        if (stat(fullPath.c_str(), &fileStat) == 0) {
            files.emplace_back(entry->d_name, fileStat);
        }
    }
    
    closedir(dir);
    
    // 显示文件信息
    for (const auto& file : files) {
        displayFileInfo(file);
    }
}

// 处理单个文件
void processFile(const std::string& filename) {
    struct stat fileStat;
    
    if (stat(filename.c_str(), &fileStat) == 0) {
        FileInfo fileInfo(filename, fileStat);
        displayFileInfo(fileInfo);
    } else {
        std::cerr << "无法获取文件信息: " << filename << std::endl;
    }
}