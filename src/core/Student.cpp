#include "sms/Student.h"

#include <iostream>
#include <utility>

namespace sms {
//move实现指针替换
Student::Student(std::string account, std::string rawPassword,
                 std::string studentId, std::string name, std::string gender,
                 std::string grade, std::string className, std::string phone)
    : User(std::move(account), std::move(rawPassword), Role::STUDENT),
      studentId_(std::move(studentId)),
      name_(std::move(name)),
      gender_(std::move(gender)),
      grade_(std::move(grade)),
      className_(std::move(className)),
      phone_(std::move(phone)) {}

Student::Student(std::string account, std::string passwordHash,
                 std::string studentId, std::string name, std::string gender,
                 std::string grade, std::string className, std::string phone,
                 HashTag, bool enabled)
    : User(std::move(account), std::move(passwordHash),
           Role::STUDENT, enabled, HashTag{}),
      studentId_(std::move(studentId)),
      name_(std::move(name)),
      gender_(std::move(gender)),
      grade_(std::move(grade)),
      className_(std::move(className)),
      phone_(std::move(phone)) {}

void Student::showMenu() const {
    std::cout << "===== 学生菜单 =====\n"
              << "1. 查看个人信息\n"
              << "2. 查询个人成绩\n"
              << "3. 查看班级 / 单科排名\n"
              << "4. 导出个人成绩单\n"
              << "0. 退出登录\n";
}

} // namespace sms
