#pragma once

#include <string>
#include <vector>

#include "sms/StudentRecord.h"
#include "sms/Teacher.h"

namespace sms {

// 教师端业务服务：
// 负责查询所辖班级学生、录入/修改成绩等操作
class TeacherService {
public:
    // dataDir 默认为 data，方便测试时切换数据目录
    explicit TeacherService(std::string dataDir = "data");

    // 根据教师账号查找其所辖班级名
    std::string findManagedClass(const Teacher& teacher) const;

    // 查询并返回所辖班级的全部学生
    std::vector<StudentRecord> listStudents(const Teacher& teacher) const;

    // 录入或修改某学生的某门课程成绩
    // 内部会校验：学生必须在本班、成绩必须在 0-100
    void inputScore(const Teacher& teacher,
                    const std::string& studentId,
                    const std::string& courseId,
                    double value);

private:
    // 拼接数据文件路径，例如 data/scores.txt
    std::string path(const std::string& file) const;

    // 检查某个学生是否在当前教师所辖班级中
    bool isStudentInManagedClass(const Teacher& teacher,
                                 const std::string& studentId) const;

    std::string dataDir_;
};

} // namespace sms