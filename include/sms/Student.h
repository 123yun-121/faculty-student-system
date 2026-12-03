#pragma once

#include <string>
#include <utility>

#include "sms/User.h"

namespace sms {

class Student : public User {
public:
    // 新建学生：rawPassword 会做哈希
    Student(std::string account, std::string rawPassword,
            std::string studentId, std::string name, std::string gender,
            std::string grade, std::string className, std::string phone);

    // 从文件还原：passwordHash 已经是哈希值
    Student(std::string account, std::string passwordHash,
            std::string studentId, std::string name, std::string gender,
            std::string grade, std::string className, std::string phone,
            HashTag, bool enabled = true);

    void showMenu() const override;
    std::string roleName() const override { return "学生"; }

    const std::string& getStudentId() const { return studentId_; }
    const std::string& getName() const { return name_; }
    const std::string& getGender() const { return gender_; }
    const std::string& getGrade() const { return grade_; }
    const std::string& getClassName() const { return className_; }
    const std::string& getPhone() const { return phone_; }

    void setName(std::string name) { name_ = std::move(name); }
    void setGender(std::string gender) { gender_ = std::move(gender); }
    void setGrade(std::string grade) { grade_ = std::move(grade); }
    void setClassName(std::string className) { className_ = std::move(className); }
    void setPhone(std::string phone) { phone_ = std::move(phone); }

private:
    std::string studentId_;
    std::string name_;
    std::string gender_;
    std::string grade_;
    std::string className_;
    std::string phone_;
};

} // namespace sms
