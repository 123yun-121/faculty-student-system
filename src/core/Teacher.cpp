#include "sms/Teacher.h"

#include <iostream>
#include <utility>

namespace sms {

Teacher::Teacher(std::string account, std::string rawPassword,
                 std::string teacherId, std::string name,
                 std::string phone, std::string managedClass)
    : User(std::move(account), std::move(rawPassword), Role::TEACHER),
      teacherId_(std::move(teacherId)),
      name_(std::move(name)),
      phone_(std::move(phone)),
      managedClass_(std::move(managedClass)) {}

Teacher::Teacher(std::string account, std::string passwordHash,
                 std::string teacherId, std::string name,
                 std::string phone, std::string managedClass,
                 HashTag, bool enabled)
    : User(std::move(account), std::move(passwordHash),
           Role::TEACHER, enabled, HashTag{}),
      teacherId_(std::move(teacherId)),
      name_(std::move(name)),
      phone_(std::move(phone)),
      managedClass_(std::move(managedClass)) {}

void Teacher::showMenu() const {
    std::cout << "===== 教师菜单 =====\n"
              << "1. 查看所辖班级学生\n"
              << "2. 录入 / 修改成绩\n"
              << "3. 刷新班级排名\n"
              << "4. 查看班级统计\n"
              << "5. 导出班级成绩单\n"
              << "0. 退出登录\n";
}

} // namespace sms 
