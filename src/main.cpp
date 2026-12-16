#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "sms/AdminMenu.h"
#include "sms/AdminService.h"
#include "sms/Session.h"
#include "sms/StudentMenu.h"
#include "sms/StudentService.h"
#include "sms/UserManager.h"
#include "sms/common.h"

using namespace sms;

int main() {
#ifdef _WIN32
    // 项目源码、数据文件、控制台统一使用 UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    UserManager users;
    AdminService adminService(users);
    StudentService studentService(users);
    std::cout << "师生管理系统\n";

    if (users.getAll().empty()) {
        std::cout << "没有账号数据，请先运行 scripts\\init_data.bat\n";
        return 0;
    }

    while (true) {
        std::cout << "\n账号（输入 q 退出）：";
        std::string account;
        if (!(std::cin >> account) || account == "q") {
            break;
        }

        std::cout << "密码：";
        std::string password;
        if (!(std::cin >> password)) {
            break;
        }

        try {
            User* user = users.login(account, password);
            LoginSession session(user->getAccount(), user->getRole());

            if (user->getRole() == Role::ADMIN) {
                runAdminMenu(adminService, *user);
            } else if (user->getRole() == Role::STUDENT) {
                runStudentMenu(studentService, *user);
            } else {
                user->showMenu();
                std::cout << "（该角色菜单由对应模块继续实现）\n";
            }
        } catch (const SmsException& e) {
            std::cout << "登录失败：" << e.what() << "\n";
        }
    }

    return 0;
}
