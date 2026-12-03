#include "sms/LogManager.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "sms/FileManager.h"
#include "sms/common.h"

namespace sms {

namespace {

std::string nowString() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    const std::tm* local = std::localtime(&time);

    std::ostringstream oss;
    if (local != nullptr) {
        oss << std::put_time(local, "%Y-%m-%d %H:%M:%S");
    }
    return oss.str();
}

// 日志一行一条记录，把可能破坏格式的字符替换掉
std::string sanitize(std::string text) {
    for (char& c : text) {
        if (c == '|') {
            c = '/';
        } else if (c == '\n' || c == '\r') {
            c = ' ';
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
}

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
}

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
        result.push_back(line);
    }
    return result;
}

bool LogManager::exportTo(const std::string& path) const {
    try {
        FileManager::writeLines(path, FileManager::readLines(logFile_));
        return true;
    } catch (const SmsException&) {
        return false;
    }
}

void LogManager::clear() {
    FileManager::writeLines(logFile_, {});
}

} // namespace sms
