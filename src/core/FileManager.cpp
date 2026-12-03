#include "sms/FileManager.h"

#include <fstream>

#include "sms/common.h"

namespace sms {

std::vector<std::string> FileManager::readLines(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        return {};   // 文件不存在按空文件处理，不抛异常
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        // Windows 换行可能留下 '\r'，去掉后再交给反序列化
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

void FileManager::writeLines(const std::string& path,
                             const std::vector<std::string>& lines) {
    std::ofstream out(path, std::ios::trunc);
    if (!out) {
        throw SmsException("无法写入文件：" + path);
    }

    for (const auto& line : lines) {
        out << line << '\n';
    }
    if (!out) {
        throw SmsException("写入文件失败：" + path);
    }
}

void FileManager::appendLine(const std::string& path, const std::string& line) {
    std::ofstream out(path, std::ios::app);
    if (!out) {
        throw SmsException("无法追加文件：" + path);
    }

    out << line << '\n';
    if (!out) {
        throw SmsException("追加文件失败：" + path);
    }
}

bool FileManager::backup(const std::string& sourcePath,
                         const std::string& backupPath) {
    std::ifstream in(sourcePath, std::ios::binary);
    if (!in) {
        return false;
    }

    std::ofstream out(backupPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }

    out << in.rdbuf();
    return out.good();
}

bool FileManager::restore(const std::string& backupPath,
                          const std::string& sourcePath) {
    return backup(backupPath, sourcePath);
}

} // namespace sms
