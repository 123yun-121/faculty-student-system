#pragma once

#include <string>
#include <vector>

namespace sms {

// 操作日志：单例，统一记录到 logs/operation.log
// 行格式：时间|账号|角色|操作|详情
class LogManager {
public:
    static LogManager& instance();

    // 所有登录、增删改查、改密、导出、批量操作成功后调用
    void record(const std::string& account,
                const std::string& roleName,
                const std::string& action,
                const std::string& detail = "");

    // 按账号、关键字检索，返回匹配的日志行
    std::vector<std::string> query(const std::string& account = "",
                                   const std::string& keyword = "") const;

    bool exportTo(const std::string& path) const;

    // 仅管理员可调；调用方自行判断权限
    void clear();

private:
    LogManager() = default;

    std::string logFile_{"logs/operation.log"};
};

} // namespace sms
