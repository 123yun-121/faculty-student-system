#include "sms/Admin.h"

#include <iostream>
#include <utility>

namespace sms {

Admin::Admin(std::string account, std::string rawPassword)
    : User(std::move(account), std::move(rawPassword), Role::ADMIN) {}

Admin::Admin(std::string account, std::string passwordHash,
             HashTag, bool enabled)
    : User(std::move(account), std::move(passwordHash),
           Role::ADMIN, enabled, HashTag{}) {}

void Admin::showMenu() const {
    std::cout << "===== 超级管理员菜单 =====\n"
              << "1. 账号管理（新增 / 删除 / 禁用 / 重置密码）\n"
              << "2. 权限管控\n"
              << "3. 全量数据管理\n"
              << "4. 查看 / 导出操作日志\n"
              << "5. 数据备份与恢复\n"
              << "0. 退出登录\n";
}

} // namespace sms 
