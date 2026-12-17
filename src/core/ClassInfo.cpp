#include "sms/ClassInfo.h"

#include <algorithm>
#include <sstream>
#include <utility>

#include "sms/common.h"

namespace sms {

ClassInfo::ClassInfo(std::string className, std::string teacherId)
    : className_(std::move(className)), teacherId_(std::move(teacherId)) {}
//添加学生
void ClassInfo::addStudent(const std::string& studentId) {
    if (std::find(studentIds_.begin(), studentIds_.end(), studentId) ==
        studentIds_.end()) {//find返回迭代器，未找到返回结束迭代器
        studentIds_.push_back(studentId);
    }
}//遍历查找比较，不重复就加入
//移除学生
bool ClassInfo::removeStudent(const std::string& studentId) {
    const auto it = std::find(studentIds_.begin(), studentIds_.end(), studentId);
    if (it == studentIds_.end()) {
        return false;
    }
    studentIds_.erase(it);
    return true;
}
//将内存中的班级对象写入txt
std::string ClassInfo::serialize() const {
    std::ostringstream oss;
    oss << className_ << '|' << teacherId_ << '|';
    for (std::size_t i = 0; i < studentIds_.size(); ++i) {
        if (i != 0) {
            oss << ',';
        }
        oss << studentIds_[i];//格式：班级名|班主任工号|学号1,学号2,学号3
    }
    return oss.str();
}
//读取txt
ClassInfo ClassInfo::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }

    if (parts.size() < 2) {
        throw SmsException("班级记录格式错误：" + line);
    }

    ClassInfo info(parts[0], parts[1]);
    if (parts.size() >= 3 && !parts[2].empty()) {
        std::stringstream students(parts[2]);
        std::string studentId;
        while (std::getline(students, studentId, ',')) {
            if (!studentId.empty()) {
                info.addStudent(studentId);
            }
        }
    }
    return info;
}

} // namespace sms
