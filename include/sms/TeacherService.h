#pragma once

#include <string>
#include <utility>
#include <vector>

#include "sms/StudentRecord.h"
#include "sms/Teacher.h"

namespace sms {

// 单科班级统计结果
struct CourseStat {
    std::string courseId;   // 课程号
    std::string courseName; // 课程名（从 subjects.txt 查）
    int count = 0;          // 有成绩人数
    double avg = 0.0;       // 平均分
    double maxScore = 0.0;  // 最高分
    double minScore = 0.0;  // 最低分
    int passCount = 0;      // 及格人数
    int failCount = 0;      // 不及格人数
    double passRate = 0.0;  // 及格率（百分比）
};

// 总分/平均分排名结果
struct StudentTotalRank {
    std::string studentId;
    std::string name;
    double total = 0.0;
    double avg = 0.0;
    int count = 0;
};

// 教师端业务服务：学生查询、成绩录入、排名、统计、导出
class TeacherService {
public:
    explicit TeacherService(std::string dataDir = "data");

    std::string findManagedClass(const Teacher& teacher) const;
    std::vector<StudentRecord> listStudents(const Teacher& teacher) const;

    // v0.2：录入/修改成绩，0-100 校验
    void inputScore(const Teacher& teacher,
                    const std::string& studentId,
                    const std::string& courseId,
                    double value);

    // v0.3：根据课程号查课程名
    std::string getCourseName(const std::string& courseId) const;

    // v0.3：班级总分/平均分排名
    std::vector<StudentTotalRank> getTotalRank(const Teacher& teacher,
                                               bool ascending = false) const;

    // v0.3：单科排名
    std::vector<std::pair<std::string, double>> getCourseRank(
        const Teacher& teacher,
        const std::string& courseId,
        bool ascending = false) const;

    // v0.3：班级各科统计
    std::vector<CourseStat> getClassStats(const Teacher& teacher) const;

    // v0.3：导出班级数据到指定 txt
    bool exportClassData(const Teacher& teacher,
                         const std::string& outPath) const;

private:
    std::string path(const std::string& file) const;
    bool isStudentInManagedClass(const Teacher& teacher,
                                 const std::string& studentId) const;

    std::string dataDir_;
};

} // namespace sms