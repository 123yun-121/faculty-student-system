#include "sms/StudentMenu.h"

#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "sms/StudentService.h"
#include "sms/User.h"
#include "sms/common.h"

namespace sms {
namespace {

std::string readToken(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::cin >> value;
    return value;
}

int readInt(const std::string& prompt) {
    std::cout << prompt;
    int value = -1;
    if (!(std::cin >> value)) {
        if (std::cin.eof()) {
            return -2;   // 输入结束：让菜单退出，避免死循环
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return -1;
    }
    return value;
}

void printLines(const std::vector<std::string>& lines) {
    if (lines.empty()) {
        std::cout << "没有记录。\n";
        return;
    }
    for (const auto& line : lines) {
        std::cout << line << "\n";
    }
}

void printMenu() {
    std::cout << "\n===== 学生菜单 =====\n"
              << "1. 查看个人信息\n"
              << "2. 查询个人成绩\n"
              << "3. 查看班级 / 单科排名\n"
              << "4. 导出个人成绩单\n"
              << "5. 修改密码\n"
              << "6. 查看登录记录\n"
              << "0. 退出登录\n";
}

// 输入课程号；输入 - 表示不筛选（全部）
std::string optional(const std::string& value) {
    return value == "-" ? "" : value;
}

} // namespace

void runStudentMenu(StudentService& service, User& student) {
    while (true) {
        printMenu();
        const int choice = readInt("请选择：");

        if (choice == -2) {
            std::cout << "\n";
            break;
        }

        try {
            switch (choice) {
                case 1: {
                    std::cout << "\n----- 个人信息 -----\n";
                    printLines(service.getInfo(student));
                    break;
                }
                case 2: {
                    const std::string cid =
                        optional(readToken("课程号（查全部输入 -）："));
                    std::cout << "\n----- 成绩查询 -----\n";
                    printLines(service.getScores(student, cid));
                    break;
                }
                case 3: {
                    std::cout << "\n----- 学业排名 -----\n";
                    printLines(service.getRank(student));
                    break;
                }
                case 4: {
                    const std::string cid =
                        optional(readToken("课程号（导出全部输入 -）："));
                    const std::string file = service.exportReport(student, cid);
                    std::cout << "已导出：" << file << "\n";
                    break;
                }
                case 5: {
                    const std::string oldPwd = readToken("原密码：");
                    const std::string newPwd = readToken("新密码：");
                    if (service.changePassword(student, oldPwd, newPwd)) {
                        std::cout << "密码修改成功。\n";
                    }
                    break;
                }
                case 6: {
                    std::cout << "\n----- 登录记录 -----\n";
                    printLines(service.getLoginRecords(student));
                    break;
                }
                case 0: {
                    std::cout << "已退出登录。\n";
                    return;
                }
                default: {
                    std::cout << "无效选择，请重新输入。\n";
                    break;
                }
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace sms
