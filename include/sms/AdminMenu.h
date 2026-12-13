#pragma once

namespace sms {

class AdminService;
class User;

// 管理员控制台菜单：账号管理、日志、备份恢复
void runAdminMenu(AdminService& service, const User& admin);

} // namespace sms
