#pragma once

#include <stdexcept>
#include <string>

namespace sms {

// 三类用户角色，与 users.txt 中的 roleInt 对应
enum class Role { STUDENT = 1, TEACHER = 2, ADMIN = 3 };

class User;

// 全系统统一异常：成绩越界、文件打不开、权限不足、账号不存在等
class SmsException : public std::runtime_error {
public:
    explicit SmsException(const std::string& msg) : std::runtime_error(msg) {}
};

inline std::string roleToStr(Role role) {
    switch (role) {
        case Role::STUDENT: return "学生";
        case Role::TEACHER: return "教师";
        case Role::ADMIN:   return "超级管理员";
    }
    return "未知";
}

inline Role roleFromInt(int value) {
    switch (value) {
        case 1: return Role::STUDENT;
        case 2: return Role::TEACHER;
        case 3: return Role::ADMIN;
        default: throw SmsException("非法角色值");
    }
}

// 权限拦截：角色不符时抛 SmsException("权限不足")
void requireRole(const User& user, Role need);

} // namespace sms
