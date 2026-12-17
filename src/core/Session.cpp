#include "sms/Session.h"

#include <sstream>
#include <utility>

#include "sms/LogManager.h"

namespace sms {
//会话构造函数：记录时间戳，写登录操作的日志
LoginSession::LoginSession(std::string account, Role role)
    : account_(std::move(account)),
      role_(role),
      begin_(std::chrono::steady_clock::now()) {//
    LogManager::instance().record(account_, roleToStr(role_), "登录");
}

LoginSession::~LoginSession() {
    //析构函数不能抛异常
    try {
        std::ostringstream detail;
        detail << "会话时长 " << seconds() << " 秒";
        LogManager::instance().record(account_, roleToStr(role_), "登出", detail.str());
    } catch (...) {
        // 日志失败不影响程序退出
    }
}
//记录会话时间
long long LoginSession::seconds() const {
    const auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now - begin_).count();
}//duration_cast精确到秒，count把seconds结构体转换成数值

} // namespace sms
