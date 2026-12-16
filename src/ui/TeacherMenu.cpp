#include "sms/TeacherMenu.h"

#include <iostream>
#include <string>

#include "sms/ImportService.h"
#include "sms/LogManager.h"
#include "sms/common.h"

namespace sms {

void runTeacherMenu(TeacherService& service, Teacher& teacher) {
    // 找到所辖班级用于顶部提示
    std::string managedClass = service.findManagedClass(teacher);

    std::cout << "\n教师：" << teacher.getAccount()
              << "，所辖班级：" << managedClass << "\n";

    while (true) {
        std::cout << "\n--- 教师菜单 ---\n"
                  << "1 查看所辖班级学生\n"
                  << "2 录入/修改成绩\n"
                  << "3 总分/平均分排名\n"
                  << "4 单科排名\n"
                  << "5 班级统计\n"
                  << "6 导出班级数据\n"
                  << "7 批量导入成绩\n"
                  << "8 模糊检索学生\n"
                  << "9 编辑学生信息\n"
                  << "10 修改密码\n"
                  << "11 查看我的登录记录\n"
                  << "0 退出登录\n"
                  << "请选择：";

        int op = -1;
        if (!(std::cin >> op)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            break;
        }

        if (op == 0) {
            break;
        }

        try {
            if (op == 1) {
                // 查看所辖班级学生列表
                auto students = service.listStudents(teacher);
                std::cout << "学号 | 姓名 | 性别 | 年级 | 电话\n";
                for (const auto& s : students) {
                    std::cout << s.studentId << " | "
                              << s.name << " | "
                              << s.gender << " | "
                              << s.grade << " | "
                              << s.phone << "\n";
                }
            } else if (op == 2) {
                // 录入/修改成绩：由 TeacherService 内部校验 0-100
                std::string sid, cid;
                double val;
                std::cout << "学号 课程号 分数：";
                std::cin >> sid >> cid >> val;
                service.inputScore(teacher, sid, cid, val);
                std::cout << "成绩已保存\n";
            } else if (op == 3) {
                // 总分/平均分排名，支持升序/降序
                int order = 1;
                std::cout << "排序方式（1 降序，0 升序）：";
                std::cin >> order;
                bool ascending = (order == 0);

                auto ranks = service.getTotalRank(teacher, ascending);
                std::cout << "名次 | 学号 | 姓名 | 总分 | 平均分\n";
                int rank = 1;
                for (const auto& r : ranks) {
                    std::cout << rank++ << " | "
                              << r.studentId << " | "
                              << r.name << " | "
                              << r.total << " | "
                              << r.avg << "\n";
                }
            } else if (op == 4) {
                // 单科排名
                std::string cid;
                int order = 1;
                std::cout << "课程号：";
                std::cin >> cid;
                std::cout << "排序方式（1 降序，0 升序）：";
                std::cin >> order;
                bool ascending = (order == 0);

                auto ranks = service.getCourseRank(teacher, cid, ascending);
                std::cout << "单科排名（"
                          << service.getCourseName(cid) << "）：\n";
                std::cout << "名次 | 学号 | 分数\n";
                int rank = 1;
                for (const auto& r : ranks) {
                    std::cout << rank++ << " | "
                              << r.first << " | "
                              << r.second << "\n";
                }
            } else if (op == 5) {
                // 班级各科统计
                auto stats = service.getClassStats(teacher);
                std::cout << "课程号 | 课程名 | 人数 | 平均分 | 最高分 | 最低分 | 及格 | 不及格 | 及格率\n";
                for (const auto& st : stats) {
                    std::cout << st.courseId << " | "
                              << st.courseName << " | "
                              << st.count << " | "
                              << st.avg << " | "
                              << st.maxScore << " | "
                              << st.minScore << " | "
                              << st.passCount << " | "
                              << st.failCount << " | "
                              << st.passRate << "%\n";
                }
            } else if (op == 6) {
                // 导出班级数据到 TXT
                std::string outPath;
                std::cout << "导出路径（例如 export/class_report.txt）：";
                std::cin >> outPath;
                service.exportClassData(teacher, outPath);
                std::cout << "导出成功：" << outPath << "\n";
            } else if (op == 7) {
                // 批量导入成绩：文件每行“学号|课程号|分数”
                std::string filePath;
                std::cout << "导入文件路径（格式：学号|课程号|分数）：";
                std::cin >> filePath;

                ImportService importService;
                int count = importService.importScoresFromTxt(teacher, filePath);
                std::cout << "成功导入 " << count << " 条成绩\n";
            } else if (op == 8) {
                // 模糊检索：按学号或姓名关键字
                std::string keyword;
                std::cout << "输入学号或姓名关键字：";
                std::cin >> keyword;

                auto students = service.searchStudents(teacher, keyword);
                if (students.empty()) {
                    std::cout << "未找到匹配学生\n";
                } else {
                    std::cout << "学号 | 姓名 | 性别 | 年级 | 电话\n";
                    for (const auto& s : students) {
                        std::cout << s.studentId << " | "
                                  << s.name << " | "
                                  << s.gender << " | "
                                  << s.grade << " | "
                                  << s.phone << "\n";
                    }
                }
            } else if (op == 9) {
                // 编辑学生信息：用编号选择字段，避免手输英文
                std::string sid;
                std::cout << "请输入要修改的学生学号：";
                std::cin >> sid;

                std::cout << "请选择要修改的字段：\n"
                          << "1 姓名\n"
                          << "2 性别\n"
                          << "3 年级\n"
                          << "4 电话\n"
                          << "0 取消\n"
                          << "请选择：";

                int fieldChoice = -1;
                std::cin >> fieldChoice;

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
                // 修改密码：会更新内存中的教师对象并回写 users.txt
                std::string newPwd;
                std::cout << "请输入新密码：";
                std::cin >> newPwd;
                service.changePassword(teacher, newPwd);
                std::cout << "密码修改成功\n";
            } else if (op == 11) {
                // 查看个人登录记录：LoginSession 已记录登录/登出日志
                auto logs = LogManager::instance().query(
                    teacher.getAccount(), "登录");

                if (logs.empty()) {
                    std::cout << "暂无登录记录\n";
                } else {
                    std::cout << "--- 我的登录记录 ---\n";
                    for (const auto& line : logs) {
                        std::cout << line << "\n";
                    }
                }
            } else {
                std::cout << "无效选项\n";
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace sms