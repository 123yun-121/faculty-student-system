#include <iostream>
#include <string>

#include "sms/Session.h"
#include "sms/UserManager.h"
#include "sms/common.h"

using namespace sms;

int main() {
    UserManager users;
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
            user->showMenu();
            std::cout << "（菜单功能由各模块继续实现）\n";
        } catch (const SmsException& e) {
            std::cout << "登录失败：" << e.what() << "\n";
        }
    }

    return 0;
}
