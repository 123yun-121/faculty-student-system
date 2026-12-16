#pragma once

#include <string>
#include <vector>

#include "sms/StudentRecord.h"
#include "sms/Teacher.h"

namespace sms {

class TeacherService {
public:
    explicit TeacherService(std::string dataDir = "data");

    // 找到教师所辖班级名
    std::string findManagedClass(const Teacher& teacher) const;

    // 列出所辖班级学生
    std::vector<StudentRecord> listStudents(const Teacher& teacher) const;

private:
    std::string path(const std::string& file) const;

    std::string dataDir_;
};

} // namespace sms




