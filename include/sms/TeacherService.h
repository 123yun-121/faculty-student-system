#pragma once

#include <string>
#include <utility>
#include <vector>

#include "sms/StudentRecord.h"
#include "sms/Teacher.h"

namespace sms {

// 单科班级统计结果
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

// 总分/平均分排名结果
struct StudentTotalRank {
    std::string studentId;
    std::string name;
    double total = 0.0;
    double avg = 0.0;
    int count = 0;
};

class TeacherService {
public:
    explicit TeacherService(std::string dataDir = "data");

    std::string findManagedClass(const Teacher& teacher) const;
    std::vector<StudentRecord> listStudents(const Teacher& teacher) const;

    // 录入/修改成绩，0-100 校验
    void inputScore(const Teacher& teacher,
                    const std::string& studentId,
                    const std::string& courseId,
                    double value);

    // 模糊检索本班学生：按学号或姓名包含关键字匹配
    std::vector<StudentRecord> searchStudents(
        const Teacher& teacher, const std::string& keyword) const;

    // 编辑本班学生信息：field 支持 name/gender/grade/phone
    void editStudent(const Teacher& teacher,
                     const std::string& studentId,
                     const std::string& field,
                     const std::string& newValue);

    // 教师修改自己的登录密码
    void changePassword(Teacher& teacher, const std::string& newRawPassword);

    std::string getCourseName(const std::string& courseId) const;

    std::vector<StudentTotalRank> getTotalRank(
        const Teacher& teacher, bool ascending = false) const;

    std::vector<std::pair<std::string, double>> getCourseRank(
        const Teacher& teacher,
        const std::string& courseId,
        bool ascending = false) const;

    std::vector<CourseStat> getClassStats(const Teacher& teacher) const;

    bool exportClassData(const Teacher& teacher,
                         const std::string& outPath) const;

private:
    std::string path(const std::string& file) const;
    bool isStudentInManagedClass(const Teacher& teacher,
                                 const std::string& studentId) const;

    std::string dataDir_;
};

} // namespace sms