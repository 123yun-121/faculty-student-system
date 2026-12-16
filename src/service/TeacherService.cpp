#include "sms/TeacherService.h"

#include <algorithm>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/LogManager.h"
#include "sms/Score.h"
#include "sms/Subject.h"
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
        // users.txt 的账号与 classes.txt 的 teacherId 对应
        if (c.getTeacherId() == teacher.getAccount()) {
            return c.getName();
        }
    }

    throw SmsException("找不到教师 " + teacher.getAccount() + " 所辖的班级");
}

// 先找到所辖班级，再按班级学生学号过滤 students.txt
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

    // 3. Score 内部校验 0-100，越界抛 SmsException
    Score newScore(studentId, courseId, value);

    // 4. 读取已有成绩：存在则修改，不存在则新增
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));
    bool found = false;

    for (auto& s : scores) {
        if (s.getStudentId() == studentId && s.getCourseId() == courseId) {
            s.setValue(value);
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

// 课程号 -> 课程名；找不到时返回课程号兜底
std::string TeacherService::getCourseName(const std::string& courseId) const {
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    for (const auto& sub : subjects) {
        if (sub.getCourseId() == courseId) {
            return sub.getName();
        }
    }
    return courseId;
}

// 总分/平均分排名
std::vector<StudentTotalRank> TeacherService::getTotalRank(
    const Teacher& teacher, bool ascending) const {
    requireRole(teacher, Role::TEACHER);

    auto students = listStudents(teacher);
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    std::map<std::string, StudentTotalRank> table;
    for (const auto& s : students) {
        StudentTotalRank item;
        item.studentId = s.studentId;
        item.name = s.name;
        table[s.studentId] = item;
    }

    for (const auto& sc : scores) {
        auto it = table.find(sc.getStudentId());
        if (it == table.end()) continue; // 非本班学生忽略

        it->second.total += sc.getValue();
        it->second.count += 1;
    }

    std::vector<StudentTotalRank> result;
    for (auto& kv : table) {
        auto& item = kv.second;
        item.avg = item.count > 0 ? item.total / item.count : 0.0;
        result.push_back(item);
    }

    std::sort(result.begin(), result.end(),
              [ascending](const StudentTotalRank& a, const StudentTotalRank& b) {
                  if (a.total != b.total) {
                      return ascending ? a.total < b.total : a.total > b.total;
                  }
                  return a.studentId < b.studentId;
              });

    return result;
}

// 单科排名
std::vector<std::pair<std::string, double>> TeacherService::getCourseRank(
    const Teacher& teacher,
    const std::string& courseId,
    bool ascending) const {
    requireRole(teacher, Role::TEACHER);

    // 验证课程号是否存在
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    bool courseExists = false;
    for (const auto& sub : subjects) {
        if (sub.getCourseId() == courseId) {
            courseExists = true;
            break;
        }
    }
    if (!courseExists) {
        throw SmsException("课程号不存在: " + courseId);
    }

    auto students = listStudents(teacher);
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    std::vector<std::string> ids;
    for (const auto& s : students) ids.push_back(s.studentId);

    std::vector<std::pair<std::string, double>> result;
    for (const auto& sc : scores) {
        if (sc.getCourseId() != courseId) continue;
        if (std::find(ids.begin(), ids.end(), sc.getStudentId()) == ids.end()) {
            continue; // 非本班忽略
        }
        result.push_back({sc.getStudentId(), sc.getValue()});
    }

    std::sort(result.begin(), result.end(),
              [ascending](const std::pair<std::string, double>& a,
                          const std::pair<std::string, double>& b) {
                  if (a.second != b.second) {
                      return ascending ? a.second < b.second : a.second > b.second;
                  }
                  return a.first < b.first;
              });

    return result;
}

// 班级统计：按课程号分组
std::vector<CourseStat> TeacherService::getClassStats(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    auto students = listStudents(teacher);
    std::vector<std::string> ids;
    for (const auto& s : students) ids.push_back(s.studentId);

    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    std::map<std::string, std::vector<double>> byCourse;
    for (const auto& sc : scores) {
        if (std::find(ids.begin(), ids.end(), sc.getStudentId()) == ids.end()) {
            continue;
        }
        byCourse[sc.getCourseId()].push_back(sc.getValue());
    }

    std::vector<CourseStat> result;
    for (const auto& kv : byCourse) {
        CourseStat st;
        st.courseId = kv.first;
        st.courseName = getCourseName(kv.first);
        st.count = static_cast<int>(kv.second.size());

        double sum = 0.0;
        st.maxScore = kv.second.front();
        st.minScore = kv.second.front();

        for (double v : kv.second) {
            sum += v;
            st.maxScore = std::max(st.maxScore, v);
            st.minScore = std::min(st.minScore, v);
            if (v >= 60.0) st.passCount++;
            else st.failCount++;
        }

        st.avg = st.count > 0 ? sum / st.count : 0.0;
        st.passRate = st.count > 0 ? 100.0 * st.passCount / st.count : 0.0;
        result.push_back(st);
    }

    return result;
}

// 导出班级数据到 TXT
bool TeacherService::exportClassData(const Teacher& teacher,
                                     const std::string& outPath) const {
    requireRole(teacher, Role::TEACHER);

    std::ostringstream out;
    out << "班级: " << findManagedClass(teacher) << "\n";
    out << "===== 学生信息 =====\n";

    auto students = listStudents(teacher);
    for (const auto& s : students) {
        out << s.studentId << "|" << s.name << "|" << s.gender
            << "|" << s.grade << "|" << s.phone << "\n";
    }

    out << "\n===== 总分/平均分排名 =====\n";
    auto ranks = getTotalRank(teacher, false);
    int rank = 1;
    for (const auto& r : ranks) {
        out << rank++ << "|" << r.studentId << "|" << r.name
            << "|总分=" << std::fixed << std::setprecision(2) << r.total
            << "|平均分=" << r.avg << "\n";
    }

    out << "\n===== 班级统计 =====\n";
    auto stats = getClassStats(teacher);
    for (const auto& st : stats) {
        out << st.courseId << "|" << st.courseName
            << "|人数=" << st.count
            << "|平均分=" << st.avg
            << "|最高分=" << st.maxScore
            << "|最低分=" << st.minScore
            << "|及格=" << st.passCount
            << "|不及格=" << st.failCount
            << "|及格率=" << st.passRate << "%\n";
    }

    std::vector<std::string> lines;
    std::istringstream in(out.str());
    std::string line;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }

    FileManager::writeLines(outPath, lines);

    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "导出班级数据", outPath);
    return true;
}

// 模糊检索本班学生：关键字匹配学号或姓名
std::vector<StudentRecord> TeacherService::searchStudents(
    const Teacher& teacher, const std::string& keyword) const {
    requireRole(teacher, Role::TEACHER);

    auto students = listStudents(teacher);
    std::vector<StudentRecord> result;

    for (const auto& s : students) {
        if (s.studentId.find(keyword) != std::string::npos ||
            s.name.find(keyword) != std::string::npos) {
            result.push_back(s);
        }
    }
    return result;
}

// 编辑本班学生信息
void TeacherService::editStudent(const Teacher& teacher,
                                 const std::string& studentId,
                                 const std::string& field,
                                 const std::string& newValue) {
    requireRole(teacher, Role::TEACHER);

    if (!isStudentInManagedClass(teacher, studentId)) {
        throw SmsException("该学生不在你所辖班级");
    }

    if (field != "name" && field != "gender" &&
        field != "grade" && field != "phone") {
        throw SmsException("不支持修改的字段: " + field);
    }

    auto allStudents = FileManager::loadAll<StudentRecord>(path("students.txt"));
    bool found = false;

    for (auto& s : allStudents) {
        if (s.studentId != studentId) continue;

        if (field == "name") s.name = newValue;
        else if (field == "gender") s.gender = newValue;
        else if (field == "grade") s.grade = newValue;
        else if (field == "phone") s.phone = newValue;

        found = true;
        break;
    }

    if (!found) {
        throw SmsException("学生不存在: " + studentId);
    }

    std::vector<std::string> lines;
    lines.reserve(allStudents.size());
    for (const auto& s : allStudents) {
        lines.push_back(s.serialize());
    }
    FileManager::writeLines(path("students.txt"), lines);

    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "编辑学生信息",
        studentId + "|" + field + "|" + newValue);
}

// 教师修改自己的登录密码
void TeacherService::changePassword(Teacher& teacher,
                                    const std::string& newRawPassword) {
    requireRole(teacher, Role::TEACHER);

    // User::changePassword 会更新内存中的密码哈希，并自动写日志
    teacher.changePassword(newRawPassword);

    // 回写 users.txt：只替换当前教师所在行，其他账号保持不变
    auto lines = FileManager::readLines(path("users.txt"));
    std::vector<std::string> out;
    out.reserve(lines.size());

    for (const auto& line : lines) {
        auto pos = line.find('|');
        std::string account = (pos == std::string::npos)
                                  ? line
                                  : line.substr(0, pos);

        if (account == teacher.getAccount()) {
            out.push_back(teacher.serialize());
        } else {
            out.push_back(line);
        }
    }

    FileManager::writeLines(path("users.txt"), out);
}

} // namespace sms