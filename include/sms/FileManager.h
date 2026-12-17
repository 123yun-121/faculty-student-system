#pragma once

#include <string>
#include <vector>

namespace sms {


class FileManager {
public:
    // 按行读整个文件；文件不存在返回空 vector（不抛异常）
    static std::vector<std::string> readLines(const std::string& path);

    // 覆盖写整个文件
    static void writeLines(const std::string& path,
                           const std::vector<std::string>& lines);

    //追加一行:九路日志时使用
    static void appendLine(const std::string& path, const std::string& line);

    //备份 / 恢复
    static bool backup(const std::string& sourcePath,
                       const std::string& backupPath);
    static bool restore(const std::string& backupPath,
                        const std::string& sourcePath);

    //模板函数定义：从本地读取数据
    template <typename T>//T为泛型数据类型
    static std::vector<T> loadAll(const std::string& path) {
        std::vector<T> result;
        for (const auto& line : readLines(path)) {//按行读取指定文件
            if (!line.empty()) {
                result.push_back(T::deserialize(line));//要求T必须传入静态函数工厂
            }
        }
        return result;
    }
};

} // namespace sms
