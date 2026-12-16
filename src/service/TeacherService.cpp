#include "sms/TeacherService.h"

#include <algorithm>
#include <utility>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/LogManager.h"
#include "sms/Score.h"
#include "sms/common.h"

namespace sms {

TeacherService::TeacherService(std::string dataDir)
    : dataDir_(std::move(dataDir)) {}

std::string TeacherService::path(const std::string& file) const {
    return dataDir_ + "/" + file;
}

// 通过 classes.txt 查找 teacherId 等于当前账号的班级
std::string TeacherService::findManagedClass(const Teacher& teacher) const {
    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));

    for (const auto& c : classes) {
        // users.txt 中的账号与 classes.txt 中的 teacherId 对应
        if (c.getTeacherId() == teacher.getAccount()) {
            return c.getName();
        }
    }

    throw SmsException("找不到教师 " + teacher.getAccount() + " 所辖的班级");
}

// 先找到所辖班级，再按班级学生学号过滤 students.txt
std::vector<StudentRecord> TeacherService::listStudents(
    const Teacher& teacher) const {
    // 权限拦截：非教师角色不能调用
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
        // 只保留属于该班级的学生
        if (std::find(ids.begin(), ids.end(), s.studentId) != ids.end()) {
            result.push_back(s);
        }
    }
    return result;
}

bool TeacherService::isStudentInManagedClass(
    const Teacher& teacher, const std::string& studentId) const {
    auto students = listStudents(teacher);
    for (const auto& s : students) {
        if (s.studentId == studentId) return true;
    }
    return false;
}

void TeacherService::inputScore(const Teacher& teacher,
                                const std::string& studentId,
                                const std::string& courseId,
                                double value) {
    // 1. 权限检查
    requireRole(teacher, Role::TEACHER);

    // 2. 只能操作自己所辖班级的学生
    if (!isStudentInManagedClass(teacher, studentId)) {
        throw SmsException("该学生不在你所辖班级");
    }

    // 3. 用 Score 构造校验 0-100，越界会在 Score 内部抛 SmsException
    Score newScore(studentId, courseId, value);

    // 4. 读取已有成绩：存在则修改，不存在则新增
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));
    bool found = false;

    for (auto& s : scores) {
        if (s.getStudentId() == studentId && s.getCourseId() == courseId) {
            s.setValue(value); // 再次校验并更新分数
            found = true;
            break;
        }
    }
    if (!found) {
        scores.push_back(newScore);
    }

    // 5. 重新序列化并写回 scores.txt
    std::vector<std::string> lines;
    lines.reserve(scores.size());
    for (const auto& s : scores) {
        lines.push_back(s.serialize());
    }
    FileManager::writeLines(path("scores.txt"), lines);

    // 6. 记录操作日志
    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "录入/修改成绩",
        studentId + "|" + courseId + "|" + std::to_string(value));
}

} // namespace sms