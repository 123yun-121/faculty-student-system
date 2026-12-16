#include "sms/TeacherMenu.h"

#include <iostream>
#include <string>

#include "sms/ImportService.h"
#include "sms/common.h"

namespace sms {

void runTeacherMenu(TeacherService& service, const Teacher& teacher) {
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
                std::string sid, cid;
                double val;
                std::cout << "学号 课程号 分数：";
                std::cin >> sid >> cid >> val;
                service.inputScore(teacher, sid, cid, val);
                std::cout << "成绩已保存\n";
            } else if (op == 3) {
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
                std::string outPath;
                std::cout << "导出路径（例如 export/class_report.txt）：";
                std::cin >> outPath;
                service.exportClassData(teacher, outPath);
                std::cout << "导出成功：" << outPath << "\n";
            } else if (op == 7) {
                // 批量导入：文件每行“学号|课程号|分数”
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
                // 编辑学生信息
                std::string sid, field, value;
                std::cout << "学号 字段(name/gender/grade/phone) 新值：";
                std::cin >> sid >> field >> value;
                service.editStudent(teacher, sid, field, value);
                std::cout << "学生信息已更新\n";
            } else {
                std::cout << "无效选项\n";
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace sms