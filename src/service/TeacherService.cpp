#include "sms/TeacherService.h"

#include <algorithm>
#include <utility>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/common.h"

namespace sms {

TeacherService::TeacherService(std::string dataDir)
    : dataDir_(std::move(dataDir)) {}

std::string TeacherService::path(const std::string& file) const {
    return dataDir_ + "/" + file;
}

std::string TeacherService::findManagedClass(const Teacher& teacher) const {
    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));

    for (const auto& c : classes) {
        if (c.getTeacherId() == teacher.getAccount()) {
            return c.getName();
        }
    }

    throw SmsException("找不到教师 " + teacher.getAccount() + " 所辖的班级");
}

std::vector<StudentRecord> TeacherService::listStudents(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    std::string className = findManagedClass(teacher);

    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));
    const ClassInfo* target = nullptr;

    for (const auto& c : classes) {
        if (c.getName() == className) {
            target = &c;
            break;
        }
    }

    if (target == nullptr) {
        throw SmsException("班级不存在: " + className);
    }

    const auto& ids = target->getStudents();
    auto allStudents = FileManager::loadAll<StudentRecord>(path("students.txt"));

    std::vector<StudentRecord> result;
    for (const auto& s : allStudents) {
        if (std::find(ids.begin(), ids.end(), s.studentId) != ids.end()) {
            result.push_back(s);
        }
    }

    return result;
}

} // namespace sms