#include "sms/AdminMenu.h"

#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "sms/AdminService.h"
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

std::string optional(const std::string& value) {
    return value == "-" ? "" : value;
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

double readDouble(const std::string& prompt) {
    std::cout << prompt;
    double value = -1.0;
    if (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return -1.0;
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

void printMainMenu() {
    std::cout << "\n===== 管理员菜单 =====\n"
              << "1. 查看所有账号\n"
              << "2. 新增学生账号\n"
              << "3. 新增教师账号\n"
              << "4. 新增管理员账号\n"
              << "5. 删除账号（仅账号）\n"
              << "6. 启用 / 禁用账号\n"
              << "7. 重置单个密码\n"
              << "8. 重置全部密码\n"
              << "9. 批量账号操作\n"
              << "10. 学生资料管理\n"
              << "11. 成绩管理\n"
              << "12. 班级管理\n"
              << "13. 课程管理\n"
              << "14. 查看操作日志\n"
              << "15. 导出操作日志\n"
              << "16. 清空操作日志\n"
              << "17. 备份数据\n"
              << "18. 恢复数据\n"
              << "0. 返回登录\n";
}

void runBatchMenu(AdminService& service, const User& admin) {
    while (true) {
        std::cout << "\n===== 批量账号操作 =====\n"
                  << "1. 批量导入学生（studentId|password|name|gender|grade|phone）\n"
                  << "2. 批量导入教师（teacherId|password|name|phone）\n"
                  << "3. 批量启用账号（一行一个账号）\n"
                  << "4. 批量禁用账号（一行一个账号）\n"
                  << "5. 批量删除账号（仅账号，一行一个账号）\n"
                  << "0. 返回\n";
        const int choice = readInt("请选择：");
        if (choice == -2) {
            return;   // 输入结束
        }
        if (choice == 0) {
            return;
        }

        try {
            switch (choice) {
                case 1: {
                    std::string path = readToken("文件路径（- 默认 data/batch_students.txt）：");
                    if (path == "-") path = "data/batch_students.txt";
                    std::cout << service.batchAddStudents(admin, path) << "\n";
                    break;
                }
                case 2: {
                    std::string path = readToken("文件路径（- 默认 data/batch_teachers.txt）：");
                    if (path == "-") path = "data/batch_teachers.txt";
                    std::cout << service.batchAddTeachers(admin, path) << "\n";
                    break;
                }
                case 3: {
                    std::string path = readToken("文件路径（- 默认 data/batch_accounts.txt）：");
                    if (path == "-") path = "data/batch_accounts.txt";
                    std::cout << service.batchSetEnabled(admin, path, true) << "\n";
                    break;
                }
                case 4: {
                    std::string path = readToken("文件路径（- 默认 data/batch_accounts.txt）：");
                    if (path == "-") path = "data/batch_accounts.txt";
                    std::cout << service.batchSetEnabled(admin, path, false) << "\n";
                    break;
                }
                case 5: {
                    std::string path = readToken("文件路径（- 默认 data/batch_accounts.txt）：");
                    if (path == "-") path = "data/batch_accounts.txt";
                    const int confirm = readInt("确认批量删除？1 确认，0 取消：");
                    if (confirm == 1) {
                        std::cout << service.batchDeleteUsers(admin, path) << "\n";
                    }
                    break;
                }
                default:
                    std::cout << "无效选项。\n";
                    break;
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void runStudentDataMenu(AdminService& service, const User& admin) {
    while (true) {
        std::cout << "\n===== 学生资料管理 =====\n"
                  << "1. 查看学生资料\n"
                  << "2. 修改学生资料\n"
                  << "3. 删除学生（账号 + 资料 + 成绩 + 班级关系）\n"
                  << "0. 返回\n";
        const int choice = readInt("请选择：");
        if (choice == -2) {
            return;   // 输入结束
        }
        if (choice == 0) {
            return;
        }

        try {
            switch (choice) {
                case 1:
                    printLines(service.listStudents(admin));
                    break;
                case 2: {
                    const std::string studentId = readToken("学号：");
                    const std::string name = optional(readToken("姓名（- 为空）："));
                    const std::string gender = optional(readToken("性别（- 为空）："));
                    const std::string grade = optional(readToken("年级（- 为空）："));
                    const std::string phone = optional(readToken("电话（- 为空）："));
                    if (service.updateStudent(admin, studentId, name, gender,
                                              grade, phone)) {
                        std::cout << "学生资料已更新。\n";
                    } else {
                        std::cout << "学生不存在。\n";
                    }
                    break;
                }
                case 3: {
                    const std::string studentId = readToken("学号：");
                    const int confirm = readInt("确认删除该学生的全部数据？1 确认，0 取消：");
                    if (confirm == 1) {
                        if (service.deleteStudent(admin, studentId)) {
                            std::cout << "学生数据已删除。\n";
                        } else {
                            std::cout << "没有找到该学生的数据。\n";
                        }
                    }
                    break;
                }
                default:
                    std::cout << "无效选项。\n";
                    break;
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void runScoreMenu(AdminService& service, const User& admin) {
    while (true) {
        std::cout << "\n===== 成绩管理 =====\n"
                  << "1. 查看成绩\n"
                  << "2. 录入 / 修改成绩\n"
                  << "3. 删除成绩\n"
                  << "0. 返回\n";
        const int choice = readInt("请选择：");
        if (choice == -2) {
            return;   // 输入结束
        }
        if (choice == 0) {
            return;
        }

        try {
            switch (choice) {
                case 1: {
                    const std::string studentId = optional(readToken("学号（- 表示全部）："));
                    const std::string courseId = optional(readToken("课程号（- 表示全部）："));
                    printLines(service.listScores(admin, studentId, courseId));
                    break;
                }
                case 2: {
                    const std::string studentId = readToken("学号：");
                    const std::string courseId = readToken("课程号：");
                    const double value = readDouble("分数（0-100）：");
                    service.setScore(admin, studentId, courseId, value);
                    std::cout << "成绩已保存。\n";
                    break;
                }
                case 3: {
                    const std::string studentId = readToken("学号：");
                    const std::string courseId = readToken("课程号：");
                    if (service.deleteScore(admin, studentId, courseId)) {
                        std::cout << "成绩已删除。\n";
                    } else {
                        std::cout << "没有找到该成绩。\n";
                    }
                    break;
                }
                default:
                    std::cout << "无效选项。\n";
                    break;
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void runClassMenu(AdminService& service, const User& admin) {
    while (true) {
        std::cout << "\n===== 班级管理 =====\n"
                  << "1. 查看班级\n"
                  << "2. 新增班级\n"
                  << "3. 删除班级\n"
                  << "4. 更换班主任\n"
                  << "5. 学生加入班级\n"
                  << "6. 学生移出班级\n"
                  << "0. 返回\n";
        const int choice = readInt("请选择：");
        if (choice == -2) {
            return;   // 输入结束
        }
        if (choice == 0) {
            return;
        }

        try {
            switch (choice) {
                case 1:
                    printLines(service.listClasses(admin));
                    break;
                case 2: {
                    const std::string className = readToken("班级名：");
                    const std::string teacherId = readToken("班主任工号：");
                    if (service.addClass(admin, className, teacherId)) {
                        std::cout << "班级已新增。\n";
                    } else {
                        std::cout << "班级已存在。\n";
                    }
                    break;
                }
                case 3: {
                    const std::string className = readToken("班级名：");
                    const int confirm = readInt("确认删除班级？1 确认，0 取消：");
                    if (confirm == 1) {
                        if (service.deleteClass(admin, className)) {
                            std::cout << "班级已删除。\n";
                        } else {
                            std::cout << "班级不存在。\n";
                        }
                    }
                    break;
                }
                case 4: {
                    const std::string className = readToken("班级名：");
                    const std::string teacherId = readToken("新班主任工号：");
                    if (service.setClassTeacher(admin, className, teacherId)) {
                        std::cout << "班主任已更换。\n";
                    } else {
                        std::cout << "班级不存在。\n";
                    }
                    break;
                }
                case 5: {
                    const std::string className = readToken("班级名：");
                    const std::string studentId = readToken("学号：");
                    if (service.addStudentToClass(admin, className, studentId)) {
                        std::cout << "学生已加入班级。\n";
                    } else {
                        std::cout << "班级不存在。\n";
                    }
                    break;
                }
                case 6: {
                    const std::string className = readToken("班级名：");
                    const std::string studentId = readToken("学号：");
                    if (service.removeStudentFromClass(admin, className, studentId)) {
                        std::cout << "学生已移出班级。\n";
                    } else {
                        std::cout << "班级或学生不在该班。\n";
                    }
                    break;
                }
                default:
                    std::cout << "无效选项。\n";
                    break;
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

void runSubjectMenu(AdminService& service, const User& admin) {
    while (true) {
        std::cout << "\n===== 课程管理 =====\n"
                  << "1. 查看课程\n"
                  << "2. 新增课程\n"
                  << "3. 修改课程名\n"
                  << "4. 删除课程\n"
                  << "0. 返回\n";
        const int choice = readInt("请选择：");
        if (choice == -2) {
            return;   // 输入结束
        }
        if (choice == 0) {
            return;
        }

        try {
            switch (choice) {
                case 1:
                    printLines(service.listSubjects(admin));
                    break;
                case 2: {
                    const std::string courseId = readToken("课程号：");
                    const std::string name = readToken("课程名：");
                    if (service.addSubject(admin, courseId, name)) {
                        std::cout << "课程已新增。\n";
                    } else {
                        std::cout << "课程号或课程名已存在。\n";
                    }
                    break;
                }
                case 3: {
                    const std::string courseId = readToken("课程号：");
                    const std::string newName = readToken("新课程名：");
                    if (service.renameSubject(admin, courseId, newName)) {
                        std::cout << "课程名已修改，成绩按课程号关联，不需要改成绩。\n";
                    } else {
                        std::cout << "课程号不存在或新课程名已存在。\n";
                    }
                    break;
                }
                case 4: {
                    const std::string courseId = readToken("课程号：");
                    const int confirm = readInt("确认删除课程？1 确认，0 取消：");
                    if (confirm == 1) {
                        if (service.deleteSubject(admin, courseId)) {
                            std::cout << "课程已删除。\n";
                        } else {
                            std::cout << "课程不存在。\n";
                        }
                    }
                    break;
                }
                default:
                    std::cout << "无效选项。\n";
                    break;
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace

void runAdminMenu(AdminService& service, const User& admin) {
    while (true) {
        printMainMenu();
        const int choice = readInt("请选择：");
        if (choice == -2) {
            return;   // 输入结束
        }

        try {
            switch (choice) {
                case 0:
                    return;
                case 1:
                    printLines(service.listUsers(admin));
                    break;
                case 2: {
                    const std::string studentId = readToken("学号（同时作为登录账号）：");
                    const std::string password = readToken("初始密码：");
                    const std::string name = optional(readToken("姓名（- 为空）："));
                    const std::string gender = optional(readToken("性别（- 为空）："));
                    const std::string grade = optional(readToken("年级（- 为空）："));
                    const std::string phone = optional(readToken("电话（- 为空）："));
                    if (service.addStudent(admin, studentId, password, name,
                                           gender, grade, phone)) {
                        std::cout << "新增学生成功：" << studentId << "\n";
                    } else {
                        std::cout << "新增失败：账号或学号已存在。\n";
                    }
                    break;
                }
                case 3: {
                    const std::string teacherId = readToken("工号（同时作为登录账号）：");
                    const std::string password = readToken("初始密码：");
                    const std::string name = optional(readToken("姓名（- 为空）："));
                    const std::string phone = optional(readToken("电话（- 为空）："));
                    if (service.addTeacher(admin, teacherId, password, name, phone)) {
                        std::cout << "新增教师成功：" << teacherId << "\n";
                    } else {
                        std::cout << "新增失败：账号或工号已存在。\n";
                    }
                    break;
                }
                case 4: {
                    const std::string account = readToken("账号：");
                    const std::string password = readToken("初始密码：");
                    if (service.addAdmin(admin, account, password)) {
                        std::cout << "新增管理员成功：" << account << "\n";
                    } else {
                        std::cout << "新增失败：账号已存在。\n";
                    }
                    break;
                }
                case 5: {
                    const std::string account = readToken("要删除的账号：");
                    if (service.deleteUser(admin, account)) {
                        std::cout << "已删除账号：" << account << "\n";
                    } else {
                        std::cout << "账号不存在。\n";
                    }
                    break;
                }
                case 6: {
                    const std::string account = readToken("账号：");
                    const int flag = readInt("1 启用，0 禁用：");
                    if (flag != 0 && flag != 1) {
                        std::cout << "输入无效。\n";
                        break;
                    }
                    if (service.setEnabled(admin, account, flag == 1)) {
                        std::cout << "已" << (flag == 1 ? "启用" : "禁用")
                                  << "：" << account << "\n";
                    } else {
                        std::cout << "账号不存在。\n";
                    }
                    break;
                }
                case 7: {
                    const std::string account = readToken("账号：");
                    const std::string password = readToken("新密码：");
                    if (service.resetPassword(admin, account, password)) {
                        std::cout << "密码已重置：" << account << "\n";
                    } else {
                        std::cout << "账号不存在。\n";
                    }
                    break;
                }
                case 8: {
                    const int confirm = readInt("确认重置全部密码？1 确认，0 取消：");
                    if (confirm != 1) {
                        break;
                    }
                    const std::string password = readToken("统一初始密码：");
                    service.resetAllPasswords(admin, password);
                    std::cout << "全部账号密码已重置。\n";
                    break;
                }
                case 9:
                    runBatchMenu(service, admin);
                    break;
                case 10:
                    runStudentDataMenu(service, admin);
                    break;
                case 11:
                    runScoreMenu(service, admin);
                    break;
                case 12:
                    runClassMenu(service, admin);
                    break;
                case 13:
                    runSubjectMenu(service, admin);
                    break;
                case 14: {
                    const std::string account = optional(readToken("账号（- 表示全部）："));
                    const std::string keyword = optional(readToken("关键字（- 表示不过滤）："));
                    printLines(service.queryLogs(admin, account, keyword));
                    break;
                }
                case 15: {
                    std::string path = readToken("导出路径（- 默认 export/operation.log）：");
                    if (path == "-") path = "export/operation.log";
                    if (service.exportLogs(admin, path)) {
                        std::cout << "日志已导出：" << path << "\n";
                    } else {
                        std::cout << "导出失败。\n";
                    }
                    break;
                }
                case 16: {
                    const int confirm = readInt("确认清空操作日志？1 确认，0 取消：");
                    if (confirm == 1) {
                        service.clearLogs(admin);
                        std::cout << "日志已清空（保留本次清空记录）。\n";
                    }
                    break;
                }
                case 17:
                    if (service.backupAll(admin)) {
                        std::cout << "数据已备份到 backup/。\n";
                    } else {
                        std::cout << "没有可备份的数据文件。\n";
                    }
                    break;
                case 18: {
                    const int confirm = readInt("确认从 backup/ 恢复？1 确认，0 取消：");
                    if (confirm != 1) {
                        break;
                    }
                    if (service.restoreAll(admin)) {
                        std::cout << "恢复完成，账号数据已重新加载，请重新登录。\n";
                        return;
                    }
                    std::cout << "没有可恢复的备份文件。\n";
                    break;
                }
                default:
                    std::cout << "无效选项。\n";
                    break;
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace sms
