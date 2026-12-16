#pragma once

#include <string>
#include <vector>

namespace sms {

class User;
class UserManager;

// 学生端业务：个人信息、成绩查询、排名、导出、改密码、登录记录（需求（一）1—5）
// 全部为只读或受限操作；每个方法都在 Service 层做角色拦截，越权直接抛 SmsException。
// 约定：课程在 scores.txt 里用 courseId 存储，展示时查 subjects.txt 换成课程名。
class StudentService {
public:
    explicit StudentService(UserManager& users,
                            std::string dataDir = "data",
                            std::string exportDir = "export");

    // （一）2 个人信息：学号 / 姓名 / 性别 / 年级 / 班级 / 联系方式，仅展示
    std::vector<std::string> getInfo(const User& student) const;

    // （一）3 成绩查询：courseId 为空查全部科目，否则只查单科；末尾附总分与平均分
    std::vector<std::string> getScores(const User& student,
                                       const std::string& courseId = "") const;

    // （一）4 学业统计：绩点、班级总分/平均分排名、单科排名
    std::vector<std::string> getRank(const User& student) const;

    // （一）5 导出个人成绩报表到 exportDir，返回生成的文件路径
    std::string exportReport(const User& student,
                             const std::string& courseId = "") const;

    // （一）1 修改个人密码：校验原密码后更新，并写回 users.txt
    bool changePassword(User& student, const std::string& oldPwd,
                        const std::string& newPwd);

    // （一）1 查看本人登录记录（从操作日志里筛出该账号的登录事件）
    std::vector<std::string> getLoginRecords(const User& student) const;

private:
    // 从登录用户取学号：优先 Student::getStudentId()，兜底用 account
    static std::string studentIdOf(const User& student);

    UserManager& users_;
    std::string dataDir_;
    std::string exportDir_;
};

} // namespace sms
