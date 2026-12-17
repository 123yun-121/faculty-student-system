#include "sms/User.h"

#include <sstream>
#include <utility>
#include <vector>

#include "sms/Admin.h"
#include "sms/Security.h"
#include "sms/Student.h"
#include "sms/Teacher.h"

namespace sms {

User::User(std::string account, std::string rawPassword,
           Role role, bool enabled)
    : account_(std::move(account)),
      passwordHash_(Security::hash(rawPassword)),
      role_(role),
      enabled_(enabled) {}//公有构造函数：将明文密码转换成哈希值储存

User::User(std::string account, std::string passwordHash,
           Role role, bool enabled, HashTag)
    : account_(std::move(account)),
      passwordHash_(std::move(passwordHash)),
      role_(role),
      enabled_(enabled) {}//避免二次哈希

bool User::checkPassword(const std::string& rawPassword) const {
    return Security::verify(rawPassword, passwordHash_);
}//比较传入密码和储存密码

void User::changePassword(const std::string& newRawPassword) {
    if (newRawPassword.empty()) {
        throw SmsException("新密码不能为空");
    }
    //修改密码，只改哈希
    passwordHash_ = Security::hash(newRawPassword);
}

std::string User::serialize() const {
    return account_ + "|" + passwordHash_ + "|" +
           std::to_string(static_cast<int>(role_)) + "|" +
           (enabled_ ? "1" : "0");
}//账号信息格式化后写入users.txt
//静态工厂模式函数:解析users.txt文件并构造对象
std::unique_ptr<User> User::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }//把token 压入parts数组

    if (parts.size() != 4) {
        throw SmsException("用户记录格式错误：" + line);
    }

    Role role;
    try {
        role = roleFromInt(std::stoi(parts[2]));//字符串转换成int型在转换成Role枚举
    } catch (const std::exception&) {
        throw SmsException("用户记录的角色字段非法：" + line);
    }//异常情况处理

    if (parts[3] != "0" && parts[3] != "1") {
        throw SmsException("用户记录的启用字段非法：" + line);
    }
    const bool enabled = (parts[3] == "1");//检查并设置启用状态
    //创造派生类对象，hash tag防止passwordhash再次哈希
    switch (role) {
        case Role::STUDENT:
            return std::make_unique<Student>(parts[0], parts[1], "", "", "",
                                             "", "", "", HashTag{}, enabled);
        case Role::TEACHER:
            return std::make_unique<Teacher>(parts[0], parts[1], "", "",
                                             "", "", HashTag{}, enabled);
        case Role::ADMIN:
            return std::make_unique<Admin>(parts[0], parts[1], HashTag{}, enabled);
    }
    throw SmsException("未知角色：" + line);
}

void requireRole(const User& user, Role need) {
    if (user.getRole() != need) {
        throw SmsException("权限不足：需要 " + roleToStr(need) +
                           "，当前为 " + roleToStr(user.getRole()));
    }
}//操作权限判定

} // namespace sms
