#include "sms/LogManager.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "sms/FileManager.h"
#include "sms/common.h"

namespace sms {

namespace {
//生成标准格式的时间戳
std::string nowString() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    const std::tm* local = std::localtime(&time);//转换成本地时间的tm结构体

    std::ostringstream oss;
    if (local != nullptr) {
        oss << std::put_time(local, "%Y-%m-%d %H:%M:%S");
    }
    return oss.str();
}

//清洗输入的文本（针对单参数）
std::string sanitize(std::string text) {
    for (char& c : text) {
        if (c == '|') {
            c = '/';//去掉|
        } else if (c == '\n' || c == '\r') {
            c = ' ';//去掉换行
        }
    }
    return text;
}

std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        parts.push_back(token);
    }
    return parts;
}

} // namespace

LogManager& LogManager::instance() {
    static LogManager manager;
    return manager;
}//公有静态成员函数：logmanager的唯一入口，只创建一个日志记录对象

void LogManager::record(const std::string& account,
                        const std::string& roleName,
                        const std::string& action,
                        const std::string& detail) {
    std::ostringstream line;
    line << nowString() << '|'
         << sanitize(account) << '|'
         << sanitize(roleName) << '|'
         << sanitize(action) << '|'
         << sanitize(detail);

    FileManager::appendLine(logFile_, line.str());
}//写日志
//日志检索
std::vector<std::string> LogManager::query(const std::string& account,
                                           const std::string& keyword) const {
    std::vector<std::string> result;
    for (const auto& line : FileManager::readLines(logFile_)) {
        if (!account.empty()) {
            const auto parts = split(line, '|');
            if (parts.size() < 2 || parts[1] != account) {
                continue;
            }
        }
        if (!keyword.empty() && line.find(keyword) == std::string::npos) {
            continue;
        }
        result.push_back(line);//返回符合的日志记录
    }
    return result;
}
//日志导出
bool LogManager::exportTo(const std::string& path) const {
    try {
        FileManager::writeLines(path, FileManager::readLines(logFile_));
        return true;//把当前日志无损复制到指定的导出路径
    } catch (const SmsException&) {
        return false;
    }
}

void LogManager::clear() {
    FileManager::writeLines(logFile_, {});
}

} // namespace sms
