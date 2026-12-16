#include "sms/TeacherMenu.h"

#include <iostream>
#include <string>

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
            } else {
                std::cout << "无效选项\n";
            }
        } catch (const SmsException& e) {
            std::cout << "操作失败：" << e.what() << "\n";
        }
    }
}

} // namespace sms