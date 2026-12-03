#pragma once

#include <chrono>
#include <string>

#include "sms/common.h"

namespace sms {

// RAII 会话：构造时记录登录，析构时自动记录登出
// 无论正常退出还是异常退出，离开作用域都会执行析构，保证日志不丢
class LoginSession {
public:
    LoginSession(std::string account, Role role);
    ~LoginSession();

    // 会话对象不可拷贝：否则析构两次，会重复写登出日志
    LoginSession(const LoginSession&) = delete;
    LoginSession& operator=(const LoginSession&) = delete;

    const std::string& getAccount() const { return account_; }
    Role getRole() const { return role_; }

    // 本次会话已持续的秒数
    long long seconds() const;

private:
    std::string account_;
    Role role_;
    std::chrono::steady_clock::time_point begin_;
};

} // namespace sms
