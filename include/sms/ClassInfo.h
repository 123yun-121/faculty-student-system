#pragma once

#include <string>
#include <utility>
#include <vector>

namespace sms {

// 班级信息：班级名、班主任工号、学生学号列表
// 文件格式：className|teacherId|studentId1,studentId2,...
class ClassInfo {
public:
    ClassInfo() = default;
    ClassInfo(std::string className, std::string teacherId);

    const std::string& getName() const { return className_; }
    const std::string& getTeacherId() const { return teacherId_; }
    const std::vector<std::string>& getStudents() const { return studentIds_; }

    void setTeacherId(std::string teacherId) { teacherId_ = std::move(teacherId); }
    void addStudent(const std::string& studentId);
    bool removeStudent(const std::string& studentId);   // 不存在返回 false

    std::string serialize() const;
    static ClassInfo deserialize(const std::string& line);

private:
    std::string className_;
    std::string teacherId_;
    std::vector<std::string> studentIds_;
};

} // namespace sms
