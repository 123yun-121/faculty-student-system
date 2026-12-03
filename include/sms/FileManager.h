#pragma once

#include <string>
#include <vector>

namespace sms {

// 文件读写统一入口：各 Service 不直接使用 fstream
class FileManager {
public:
    // 按行读整个文件；文件不存在返回空 vector（不抛异常）
    static std::vector<std::string> readLines(const std::string& path);

    // 覆盖写整个文件
    static void writeLines(const std::string& path,
                           const std::vector<std::string>& lines);

    // 追加一行
    static void appendLine(const std::string& path, const std::string& line);

    // 备份 / 恢复（（五）2）
    static bool backup(const std::string& sourcePath,
                       const std::string& backupPath);
    static bool restore(const std::string& backupPath,
                        const std::string& sourcePath);

    // 读 → 反序列化 → vector<T>，要求 T 提供 static T deserialize(const std::string&)
    template <typename T>
    static std::vector<T> loadAll(const std::string& path) {
        std::vector<T> result;
        for (const auto& line : readLines(path)) {
            if (!line.empty()) {
                result.push_back(T::deserialize(line));
            }
        }
        return result;
    }
};

} // namespace sms
