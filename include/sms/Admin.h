#pragma once

#include <string>

#include "sms/User.h"

namespace sms {

class Admin : public User {
public:
    Admin(std::string account, std::string rawPassword);

    Admin(std::string account, std::string passwordHash,
          HashTag, bool enabled = true);

    void showMenu() const override;
    std::string roleName() const override { return "超级管理员"; }
};

} // namespace sms
