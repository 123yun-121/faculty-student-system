#pragma once

#include <string>
#include <utility>
#include <vector>

#include "sms/StudentRecord.h"
#include "sms/Teacher.h"

namespace sms {

class UserManager;

// 单科班级统计结果（缺考按 0 分计）
struct CourseStat {
    std::string courseId;
    std::string courseName;
    int count = 0;
    double avg = 0.0;
    double maxScore = 0.0;
    double minScore = 0.0;
    int passCount = 0;
    int failCount = 0;
    double passRate = 0.0;
};

// 总分/绩点排名结果（绩点按该生全部课程的平均分换算）
struct StudentTotalRank {
    std::string studentId;
    std::string name;
    double total = 0.0;
    double gpa = 0.0;
    int count = 0;
    int rank = 0;
};

// 单科排名结果（缺考按 0 分参与）
struct CourseRankItem {
    std::string studentId;
    std::string name;
    double score = 0.0;
    int rank = 0;
};

class TeacherService {
public:
    // 传入 UserManager，改密时统一通过 users_.save() 落盘
    explicit TeacherService(UserManager& users, std::string dataDir = "data");

    // 返回第一个所辖班级，兼容旧接口
    std::string findManagedClass(const Teacher& teacher) const;

    // 返回教师所辖的全部班级
    std::vector<std::string> listManagedClasses(const Teacher& teacher) const;

    // 返回所辖全部班级的学生
    std::vector<StudentRecord> listStudents(const Teacher& teacher) const;

    // 录入/修改成绩：校验学生在本班、课程号存在、分数 0-100
    void inputScore(const Teacher& teacher,
                    const std::string& studentId,
                    const std::string& courseId,
                    double value);

    // 根据课程号查课程名，找不到时返回课程号兜底
    std::string getCourseName(const std::string& courseId) const;

    // 模糊检索本班学生：按学号或姓名
    std::vector<StudentRecord> searchStudents(
        const Teacher& teacher, const std::string& keyword) const;

    // 编辑本班学生信息：field 支持 name/gender/grade/phone
    void editStudent(const Teacher& teacher,
                     const std::string& studentId,
                     const std::string& field,
                     const std::string& newValue);

    // 验证原密码，不正确时抛 SmsException
    void verifyPassword(const Teacher& teacher,
                        const std::string& rawPassword) const;

    // 教师修改自己的登录密码：内部再次验证原密码
    void changePassword(Teacher& teacher,
                        const std::string& oldRawPassword,
                        const std::string& newRawPassword);

    // 总分/平均分排名，使用 GradeRule 并列名次
    std::vector<StudentTotalRank> getTotalRank(
        const Teacher& teacher, bool ascending = false) const;

    // 单科排名：本班全员参与，缺考按 0
    std::vector<CourseRankItem> getCourseRank(
        const Teacher& teacher,
        const std::string& courseId,
        bool ascending = false) const;

    // 班级统计：本班全员参与，缺考按 0
    std::vector<CourseStat> getClassStats(const Teacher& teacher) const;

    // 导出班级数据：学生信息、全科成绩单、总分排名、单科排名、统计
    bool exportClassData(const Teacher& teacher,
                         const std::string& outPath) const;

private:
    std::string path(const std::string& file) const;
    bool isStudentInManagedClass(const Teacher& teacher,
                                 const std::string& studentId) const;
    bool courseExists(const std::string& courseId) const;

    UserManager& users_;
    std::string dataDir_;
};

} // namespace sms