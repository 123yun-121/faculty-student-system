#pragma once

#include <string>
#include <utility>

#include "sms/User.h"

namespace sms {

class Teacher : public User {
public:
    // 新建教师：rawPassword 会做哈希
    Teacher(std::string account, std::string rawPassword,
            std::string teacherId, std::string name,
            std::string phone, std::string managedClass);

    // 从文件还原：passwordHash 已经是哈希值
    Teacher(std::string account, std::string passwordHash,
            std::string teacherId, std::string name,
            std::string phone, std::string managedClass,
            HashTag, bool enabled = true);

    void showMenu() const override;
    std::string roleName() const override { return "教师"; }

    const std::string& getTeacherId() const { return teacherId_; }
    const std::string& getName() const { return name_; }
    const std::string& getPhone() const { return phone_; }
    const std::string& getManagedClass() const { return managedClass_; }

    void setName(std::string name) { name_ = std::move(name); }
    void setPhone(std::string phone) { phone_ = std::move(phone); }
    void setManagedClass(std::string managedClass) {
        managedClass_ = std::move(managedClass);
    }

private:
    std::string teacherId_;
    std::string name_;
    std::string phone_;
    std::string managedClass_;   // 所辖班级
};

} // namespace sms
