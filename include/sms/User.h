#pragma once//防止头文件被包含

#include <memory>
#include <string>

#include "sms/common.h"

namespace sms {

// 反序列化专用标签
struct HashTag {};//防止密码二次哈希

// 抽象基类：三类用户的公共身份与行为
class User {
public:
    // 普通构造：rawPassword 会经 Security::hash 转成哈希后保存
    User(std::string account, std::string rawPassword,
         Role role, bool enabled = true);

    virtual ~User() = default;//虚析构函数实现多态：释放内存

    // 用户对象代表唯一账号，禁止拷贝，避免切片和重复所有权
    User(const User&) = delete;
    User& operator=(const User&) = delete;
    //读取受保护的成员（const不能修改）
    const std::string& getAccount() const { return account_; }
    Role getRole() const { return role_; }
    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }//实现启用/禁用

    bool checkPassword(const std::string& rawPassword) const;
    void changePassword(const std::string& newRawPassword);//修改密码

    virtual void showMenu() const = 0;//纯虚函数：各角色控制台菜单
    virtual std::string roleName() const = 0;//纯虚函数：写日志是获取身份

    // 认证行：account|passwordHash|roleInt|enabled
    // 业务信息由 Service 另存 students.txt / teachers.txt，不在这里重写
    virtual std::string serialize() const;//普通虚函数：账号信息格式化输出

    //静态工厂：按 users.txt 中的角色字段创建对应派生类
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
