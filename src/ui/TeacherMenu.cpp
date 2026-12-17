#include "sms/TeacherMenu.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "sms/ImportService.h"
#include "sms/LogManager.h"
#include "sms/Table.h"
#include "sms/common.h"

namespace sms {

namespace {

// 读取整数：输入非数字时提示重输，不直接退出
int readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        int value;
        if (std::cin >> value) {
            std::cin.ignore(10000, '\n');
            return value;
        }

        if (std::cin.eof()) return 0;

        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "输入无效，请输入数字\n";
    }
}

// 读取浮点数：输入非数字时提示重输
double readDouble(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        double value;
        if (std::cin >> value) {
            std::cin.ignore(10000, '\n');
            return value;
        }

        if (std::cin.eof()) return 0.0;

        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "输入无效，请输入数字\n";
    }
}

std::string formatNumber(double value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string formatFixed(double value, int precision) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string>>& rows) {
    if (rows.empty()) {
        std::cout << "没有记录。\n";
        return;
    }
    for (const auto& line : formatTable(headers, rows)) {
        std::cout << line << "\n";
    }
}

} // namespace

void runTeacherMenu(TeacherService& service, Teacher& teacher) {
    // 支持多班级：顶部显示全部所辖班级
    auto classNames = service.listManagedClasses(teacher);
    std::string classText;
    for (size_t i = 0; i < classNames.size(); ++i) {
        if (i > 0) classText += ", ";
        classText += classNames[i];
    }

    std::cout << "\n教师：" << teacher.getAccount()
              << "，所辖班级：" << classText << "\n";

    while (true) {
        std::cout << "\n--- 教师菜单 ---\n"
                  << "1 查看所辖班级学生\n"
                  << "2 录入/修改成绩\n"
                  << "3 总分 / 绩点排名\n"
                  << "4 单科排名\n"
                  << "5 班级统计\n"
                  << "6 导出班级数据\n"
                  << "7 批量导入成绩\n"
                  << "8 模糊检索学生\n"
                  << "9 编辑学生信息\n"
                  << "10 修改密码\n"
                  << "11 查看我的登录记录\n"
                  << "0 退出登录\n";

        int op = readInt("请选择：");

        if (op == 0) {
            break;
        }

        try {
            if (op == 1) {
                auto students = service.listStudents(teacher);
                std::vector<std::vector<std::string>> rows;
                for (const auto& s : students) {
                    rows.push_back({s.studentId, s.name, s.gender, s.grade,
                                    s.phone});
                }
                printTable({"学号", "姓名", "性别", "年级", "电话"}, rows);
            } else if (op == 2) {
                std::string sid, cid;
                std::cout << "学号 课程号：";
                std::cin >> sid >> cid;
                double val = readDouble("分数：");
                service.inputScore(teacher, sid, cid, val);
                std::cout << "成绩已保存\n";
            } else if (op == 3) {
                int order = readInt("排序方式（1 降序，0 升序）：");
                bool ascending = (order == 0);

                auto ranks = service.getTotalRank(teacher, ascending);
                std::vector<std::vector<std::string>> rows;
                for (const auto& r : ranks) {
                    rows.push_back({std::to_string(r.rank), r.studentId, r.name,
                                    formatNumber(r.total),
                                    formatFixed(r.gpa, 1)});
                }
                printTable({"名次", "学号", "姓名", "总分", "绩点"}, rows);
            } else if (op == 4) {
                std::string cid;
                std::cout << "课程号：";
                std::cin >> cid;
                int order = readInt("排序方式（1 降序，0 升序）：");
                bool ascending = (order == 0);

                auto ranks = service.getCourseRank(teacher, cid, ascending);
                std::cout << "单科排名（"
                          << service.getCourseName(cid)
                          << "，缺考按0分计）：\n";
                std::vector<std::vector<std::string>> rows;
                for (const auto& r : ranks) {
                    rows.push_back({std::to_string(r.rank), r.studentId, r.name,
                                    formatNumber(r.score)});
                }
                printTable({"名次", "学号", "姓名", "分数"}, rows);
            } else if (op == 5) {
                auto stats = service.getClassStats(teacher);
                std::cout << "统计口径：本班全员，缺考按0分计\n";
                std::vector<std::vector<std::string>> rows;
                for (const auto& st : stats) {
                    rows.push_back({st.courseId, st.courseName,
                                    std::to_string(st.count),
                                    formatNumber(st.avg),
                                    formatNumber(st.maxScore),
                                    formatNumber(st.minScore),
                                    std::to_string(st.passCount),
                                    std::to_string(st.failCount),
                                    formatNumber(st.passRate) + "%"});
                }
                printTable({"课程号", "课程名", "人数", "平均分", "最高分",
                            "最低分", "及格", "不及格", "及格率"}, rows);
            } else if (op == 6) {
                std::string outPath;
                std::cout << "导出路径（例如 export/class_report.txt）：";
                std::cin >> outPath;
                service.exportClassData(teacher, outPath);
                std::cout << "导出成功：" << outPath << "\n";
            } else if (op == 7) {
                std::string filePath;
                std::cout << "导入文件路径（格式：学号|课程号|分数，例如 data/import_scores.txt）：";
                std::cin >> filePath;

                ImportService importService;
                int count = importService.importScoresFromTxt(teacher, filePath);
                std::cout << "成功导入 " << count << " 条成绩\n";
            } else if (op == 8) {
                std::string keyword;
                std::cout << "输入学号或姓名关键字：";
                std::cin >> keyword;

                auto students = service.searchStudents(teacher, keyword);
                if (students.empty()) {
                    std::cout << "未找到匹配学生\n";
                } else {
                    std::vector<std::vector<std::string>> rows;
                    for (const auto& s : students) {
                        rows.push_back({s.studentId, s.name, s.gender, s.grade,
                                        s.phone});
                    }
                    printTable({"学号", "姓名", "性别", "年级", "电话"}, rows);
                }
            } else if (op == 9) {
                std::string sid;
                std::cout << "请输入要修改的学生学号：";
                std::cin >> sid;

                std::cout << "请选择要修改的字段：\n"
                          << "1 姓名\n"
                          << "2 性别\n"
                          << "3 年级\n"
                          << "4 电话\n"
                          << "0 取消\n";
                int fieldChoice = readInt("请选择：");

                if (fieldChoice == 0) {
                    std::cout << "已取消\n";
                    continue;
                }

                std::string field;
                if (fieldChoice == 1) field = "name";
                else if (fieldChoice == 2) field = "gender";
                else if (fieldChoice == 3) field = "grade";
                else if (fieldChoice == 4) field = "phone";
                else {
                    std::cout << "无效字段选项\n";
                    continue;
                }

                std::string value;
                std::cout << "请输入新值：";
                std::cin >> value;

                service.editStudent(teacher, sid, field, value);
                std::cout << "学生信息已更新\n";
            } else if (op == 10) {
                std::string oldPwd;
                std::cout << "请输入原密码：";
                std::cin >> oldPwd;

                // 先验证原密码，错误不会继续问新密码
                service.verifyPassword(teacher, oldPwd);

                std::string newPwd;
                std::cout << "请输入新密码：";
                std::cin >> newPwd;

                service.changePassword(teacher, oldPwd, newPwd);
                std::cout << "密码修改成功\n";
            } else if (op == 11) {
                // 先查该账号全部日志，再按字段精确筛选登录/登出
                auto logs = LogManager::instance().query(teacher.getAccount());

                std::vector<std::string> matched;
                for (const auto& line : logs) {
                    std::stringstream ss(line);
                    std::string token;
                    std::vector<std::string> parts;
                    while (std::getline(ss, token, '|')) {
                        parts.push_back(token);
                    }
                    if (parts.size() >= 4 &&
                        (parts[3] == "登录" || parts[3] == "登出")) {
                        matched.push_back(line);
                    }
                }

                if (matched.empty()) {
                    std::cout << "暂无登录记录\n";
                } else {
                    std::cout << "--- 我的登录记录 ---\n";
                    for (const auto& line : matched) {
                        std::cout << line << "\n";
                    }
                }

                // readInt 已经吃掉选择菜单那一行的回车，这里只等一次回车
                std::cout << "\n按回车返回菜单...";
                std::cin.get();
            } else {
                std::cout << "无效选项\n";
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace sms