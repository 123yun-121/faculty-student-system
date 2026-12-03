#pragma once

#include <memory>
#include <string>
#include <vector>

#include "sms/User.h"

namespace sms {

// 账号管理：登录、增删、重置密码、启用/禁用、读写 users.txt
class UserManager {
public:
    explicit UserManager(std::string userFile = "data/users.txt");

    // 登录成功返回指向内部对象的非拥有指针（生命周期由 UserManager 管理）
    // 账号不存在、密码错误、账号被禁用时抛 SmsException
    User* login(const std::string& account, const std::string& rawPassword);

    // 接管 user 的所有权；账号已存在时返回 false
    bool addUser(std::unique_ptr<User> user);

    bool deleteUser(const std::string& account);
    bool resetPassword(const std::string& account, const std::string& newRawPassword);
    bool setEnabled(const std::string& account, bool enabled);

    void load();
    void save() const;

    const std::vector<std::unique_ptr<User>>& getAll() const { return users_; }

private:
    std::vector<std::unique_ptr<User>> users_;
    std::string userFile_;
};

} // namespace sms
