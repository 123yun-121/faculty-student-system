#include "sms/TeacherService.h"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/GradeRule.h"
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

std::vector<std::string> TeacherService::listManagedClasses(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));
    std::vector<std::string> names;

    for (const auto& c : classes) {
        if (c.getTeacherId() == teacher.getAccount()) {
            names.push_back(c.getName());
        }
    }

    if (names.empty()) {
        throw SmsException("找不到教师 " + teacher.getAccount() + " 所辖的班级");
    }
    return names;
}

std::string TeacherService::findManagedClass(const Teacher& teacher) const {
    auto names = listManagedClasses(teacher);
    return names.front();
}

std::vector<StudentRecord> TeacherService::listStudents(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    // 支持教师管理多个班级：合并所有匹配班级的学生学号
    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));
    std::vector<std::string> ids;

    for (const auto& c : classes) {
        if (c.getTeacherId() != teacher.getAccount()) continue;

        const auto& list = c.getStudents();
        ids.insert(ids.end(), list.begin(), list.end());
    }

    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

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

bool TeacherService::courseExists(const std::string& courseId) const {
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    for (const auto& sub : subjects) {
        if (sub.getCourseId() == courseId) return true;
    }
    return false;
}

void TeacherService::inputScore(const Teacher& teacher,
                                const std::string& studentId,
                                const std::string& courseId,
                                double value) {
    requireRole(teacher, Role::TEACHER);

    if (!isStudentInManagedClass(teacher, studentId)) {
        throw SmsException("该学生不在你所辖班级");
    }

    // 新增：单条录入也必须校验课程号存在
    if (!courseExists(courseId)) {
        throw SmsException("课程号不存在: " + courseId);
    }

    Score newScore(studentId, courseId, value);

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

    std::vector<std::string> lines;
    lines.reserve(scores.size());
    for (const auto& s : scores) {
        lines.push_back(s.serialize());
    }
    FileManager::writeLines(path("scores.txt"), lines);

    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "录入/修改成绩",
        studentId + "|" + courseId + "|" + std::to_string(value));
}

std::string TeacherService::getCourseName(const std::string& courseId) const {
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    for (const auto& sub : subjects) {
        if (sub.getCourseId() == courseId) {
            return sub.getName();
        }
    }
    return courseId;
}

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
        if (it == table.end()) continue;

        it->second.total += sc.getValue();
        it->second.count += 1;
    }

    std::vector<StudentTotalRank> result;
    for (auto& kv : table) {
        auto& item = kv.second;
        item.avg = item.count > 0 ? item.total / item.count : 0.0;
        result.push_back(item);
    }

    std::stable_sort(result.begin(), result.end(),
              [ascending](const StudentTotalRank& a, const StudentTotalRank& b) {
                  if (a.total != b.total) {
                      return ascending ? a.total < b.total : a.total > b.total;
                  }
                  return a.studentId < b.studentId;
              });

    // 统一使用 GradeRule：同分并列 1,2,2,4
    std::vector<double> values;
    values.reserve(result.size());
    for (const auto& r : result) {
        values.push_back(ascending ? -r.total : r.total);
    }

    auto ranks = GradeRule::rankOf(values);
    for (size_t i = 0; i < result.size(); ++i) {
        result[i].rank = ranks[i];
    }

    return result;
}

std::vector<CourseRankItem> TeacherService::getCourseRank(
    const Teacher& teacher,
    const std::string& courseId,
    bool ascending) const {
    requireRole(teacher, Role::TEACHER);

    if (!courseExists(courseId)) {
        throw SmsException("课程号不存在: " + courseId);
    }

    auto students = listStudents(teacher);
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    std::map<std::string, double> scoreMap;
    for (const auto& sc : scores) {
        if (sc.getCourseId() == courseId) {
            scoreMap[sc.getStudentId()] = sc.getValue();
        }
    }

    // 本班全员参与排名；没有成绩的学生按 0 分
    std::vector<CourseRankItem> result;
    for (const auto& s : students) {
        CourseRankItem item;
        item.studentId = s.studentId;
        item.name = s.name;

        auto it = scoreMap.find(s.studentId);
        item.score = (it == scoreMap.end()) ? 0.0 : it->second;

        result.push_back(item);
    }

    std::stable_sort(result.begin(), result.end(),
              [ascending](const CourseRankItem& a, const CourseRankItem& b) {
                  if (a.score != b.score) {
                      return ascending ? a.score < b.score : a.score > b.score;
                  }
                  return a.studentId < b.studentId;
              });

    std::vector<double> values;
    values.reserve(result.size());
    for (const auto& r : result) {
        values.push_back(ascending ? -r.score : r.score);
    }

    auto ranks = GradeRule::rankOf(values);
    for (size_t i = 0; i < result.size(); ++i) {
        result[i].rank = ranks[i];
    }

    return result;
}

std::vector<CourseStat> TeacherService::getClassStats(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    auto students = listStudents(teacher);
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    std::map<std::pair<std::string, std::string>, double> scoreMap;
    for (const auto& sc : scores) {
        scoreMap[{sc.getStudentId(), sc.getCourseId()}] = sc.getValue();
    }

    // 统计口径：本班全员参与，缺考/未录入按 0 分
    std::vector<CourseStat> result;
    for (const auto& sub : subjects) {
        CourseStat st;
        st.courseId = sub.getCourseId();
        st.courseName = sub.getName();
        st.count = static_cast<int>(students.size());

        if (st.count == 0) {
            result.push_back(st);
            continue;
        }

        double sum = 0.0;
        st.maxScore = 0.0;
        st.minScore = 100.0;

        for (const auto& s : students) {
            double v = 0.0;
            auto it = scoreMap.find({s.studentId, st.courseId});
            if (it != scoreMap.end()) v = it->second;

            sum += v;
            st.maxScore = std::max(st.maxScore, v);
            st.minScore = std::min(st.minScore, v);

            if (v >= 60.0) st.passCount++;
            else st.failCount++;
        }

        st.avg = sum / st.count;
        st.passRate = 100.0 * st.passCount / st.count;
        result.push_back(st);
    }

    return result;
}

bool TeacherService::exportClassData(const Teacher& teacher,
                                     const std::string& outPath) const {
    requireRole(teacher, Role::TEACHER);

    // 检查导出目录是否存在，给出明确提示
    std::filesystem::path p(outPath);
    if (p.has_parent_path()) {
        std::error_code ec;
        if (!std::filesystem::exists(p.parent_path(), ec)) {
            throw SmsException("导出目录不存在: " + p.parent_path().string());
        }
    }

    auto classNames = listManagedClasses(teacher);
    std::string classText;
    for (size_t i = 0; i < classNames.size(); ++i) {
        if (i > 0) classText += ", ";
        classText += classNames[i];
    }

    auto students = listStudents(teacher);
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    std::map<std::pair<std::string, std::string>, double> scoreMap;
    for (const auto& sc : scores) {
        scoreMap[{sc.getStudentId(), sc.getCourseId()}] = sc.getValue();
    }

    std::ostringstream out;
    out << "班级: " << classText << "\n";

    out << "===== 学生信息 =====\n";
    for (const auto& s : students) {
        out << "学号: " << s.studentId << "\n"
            << "姓名: " << s.name << "\n"
            << "性别: " << s.gender << "\n"
            << "年级: " << s.grade << "\n"
            << "电话: " << s.phone << "\n\n";
    }

    out << "===== 全科成绩单（缺考按0分计） =====\n";
    for (const auto& s : students) {
        out << "学号: " << s.studentId << " 姓名: " << s.name << "\n";
        for (const auto& sub : subjects) {
            double v = 0.0;
            auto it = scoreMap.find({s.studentId, sub.getCourseId()});
            if (it != scoreMap.end()) v = it->second;

            out << "  " << sub.getCourseId() << " "
                << sub.getName() << ": "
                << std::fixed << std::setprecision(2) << v << "\n";
        }
        out << "\n";
    }

    out << "===== 总分/平均分排名 =====\n";
    auto ranks = getTotalRank(teacher, false);
    for (const auto& r : ranks) {
        out << "名次: " << r.rank
            << " 学号: " << r.studentId
            << " 姓名: " << r.name
            << " 总分: " << std::fixed << std::setprecision(2) << r.total
            << " 平均分: " << r.avg << "\n";
    }

    out << "\n===== 单科排名表 =====\n";
    for (const auto& sub : subjects) {
        out << "课程: " << sub.getCourseId() << " " << sub.getName() << "\n";
        auto courseRanks = getCourseRank(teacher, sub.getCourseId(), false);
        for (const auto& r : courseRanks) {
            out << "  名次: " << r.rank
                << " 学号: " << r.studentId
                << " 姓名: " << r.name
                << " 分数: " << std::fixed << std::setprecision(2) << r.score
                << "\n";
        }
        out << "\n";
    }

    out << "===== 班级统计（缺考按0分计） =====\n";
    auto stats = getClassStats(teacher);
    for (const auto& st : stats) {
        out << "课程号: " << st.courseId
            << " 课程名: " << st.courseName
            << " 人数: " << st.count
            << " 平均分: " << std::fixed << std::setprecision(2) << st.avg
            << " 最高分: " << st.maxScore
            << " 最低分: " << st.minScore
            << " 及格: " << st.passCount
            << " 不及格: " << st.failCount
            << " 及格率: " << st.passRate << "%\n";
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

void TeacherService::changePassword(Teacher& teacher,
                                    const std::string& newRawPassword) {
    requireRole(teacher, Role::TEACHER);

    teacher.changePassword(newRawPassword);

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

    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "修改密码", "");
}

} // namespace sms