#include "sms/Session.h"

#include <sstream>
#include <utility>

#include "sms/LogManager.h"

namespace sms {

LoginSession::LoginSession(std::string account, Role role)
    : account_(std::move(account)),
      role_(role),
      begin_(std::chrono::steady_clock::now()) {
    LogManager::instance().record(account_, roleToStr(role_), "登录");
}

LoginSession::~LoginSession() {
    // 析构函数不能抛异常，否则 std::terminate
    try {
        std::ostringstream detail;
        detail << "会话时长 " << seconds() << " 秒";
        LogManager::instance().record(account_, roleToStr(role_), "登出", detail.str());
    } catch (...) {
        // 日志失败不影响程序退出
    }
}

long long LoginSession::seconds() const {
    const auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now - begin_).count();
}

} // namespace sms
