#pragma once

#include <memory>
#include <string>

#include "sms/common.h"

namespace sms {

// 反序列化专用标签：表示传入的字符串已经是哈希值，不要再次哈希
struct HashTag {};

// 抽象基类：三类用户的公共身份与行为
class User {
public:
    // 普通构造：rawPassword 会经 Security::hash 转成哈希后保存
    User(std::string account, std::string rawPassword,
         Role role, bool enabled = true);

    virtual ~User() = default;

    // 用户对象代表唯一账号，禁止拷贝，避免切片和重复所有权
    User(const User&) = delete;
    User& operator=(const User&) = delete;

    const std::string& getAccount() const { return account_; }
    Role getRole() const { return role_; }
    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }

    bool checkPassword(const std::string& rawPassword) const;
    void changePassword(const std::string& newRawPassword);

    virtual void showMenu() const = 0;                 // 纯虚：各角色菜单
    virtual std::string roleName() const = 0;          // 纯虚：角色名

    // 认证行：account|passwordHash|roleInt|enabled
    // 业务信息由 Service 另存 students.txt / teachers.txt，不在这里重写
    virtual std::string serialize() const;

    // 工厂：按 users.txt 中的角色字段创建对应派生类
    static std::unique_ptr<User> deserialize(const std::string& line);

protected:
    // 反序列化专用构造：passwordHash 已经是哈希值，不再二次哈希
    User(std::string account, std::string passwordHash,
         Role role, bool enabled, HashTag);

    std::string account_;
    std::string passwordHash_;
    Role role_;
    bool enabled_;
};

} // namespace sms
