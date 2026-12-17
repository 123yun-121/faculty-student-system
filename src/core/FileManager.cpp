#include "sms/FileManager.h"

#include <fstream>

#include "sms/common.h"

namespace sms {
//按行读取文本
std::vector<std::string> FileManager::readLines(const std::string& path) {
    std::ifstream in(path);//创建输入流对象in，尝试打开path路径文件
    if (!in) {
        return {};//文件不存在返回空vector
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {//按行读取流对象
        // Windows 换行可能留下 '\r'，去掉后再交给反序列化
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();//去掉末尾字符\r
        }
        lines.push_back(line);
    }
    return lines;
}
//覆盖写入
void FileManager::writeLines(const std::string& path,
                             const std::vector<std::string>& lines) {
    std::ofstream out(path, std::ios::trunc);//写入，存在旧的就覆盖
    if (!out) {
        throw SmsException("无法写入文件：" + path);
    }//建立写入通道时受阻

    for (const auto& line : lines) {
        out << line << '\n';
    }
    if (!out) {
        throw SmsException("写入文件失败：" + path);
    }//文件流成功打开，但是写入时异常
}
//单行追加
void FileManager::appendLine(const std::string& path, const std::string& line) {
    std::ofstream out(path, std::ios::app);//追加写入
    if (!out) {
        throw SmsException("无法追加文件：" + path);
    }

    out << line << '\n';
    if (!out) {
        throw SmsException("追加文件失败：" + path);
    }
}
//文件二进制备份
bool FileManager::backup(const std::string& sourcePath,
                         const std::string& backupPath) {
    std::ifstream in(sourcePath, std::ios::binary);
    if (!in) {
        return false;
    }//建立读取通道

    std::ofstream out(backupPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }//建立写入通道

    out << in.rdbuf();//把in缓冲区里的所有字节输到目标文件
    return out.good();
}
//文件恢复
bool FileManager::restore(const std::string& backupPath,
                          const std::string& sourcePath) {
    return backup(backupPath, sourcePath);
}

} // namespace sms
