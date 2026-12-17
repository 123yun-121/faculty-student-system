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
#include "sms/Table.h"
#include "sms/UserManager.h"
#include "sms/common.h"

namespace sms {

namespace {

std::string formatFixed(double value, int precision) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

} // namespace

TeacherService::TeacherService(UserManager& users, std::string dataDir)
    : users_(users), dataDir_(std::move(dataDir)) {}

std::string TeacherService::path(const std::string& file) const {
    return dataDir_ + "/" + file;
}

// 返回教师所辖的全部班级名
std::vector<std::string> TeacherService::listManagedClasses(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));
    std::vector<std::string> names;

    for (const auto& c : classes) {
        // users.txt 登录得到的 Teacher 业务字段为空，classes.txt 用 teacherId 关联账号
        if (c.getTeacherId() == teacher.getAccount()) {
            names.push_back(c.getName());
        }
    }

    if (names.empty()) {
        throw SmsException("找不到教师 " + teacher.getAccount() + " 所辖的班级");
    }
    return names;
}

// 兼容旧接口：只返回第一个所辖班级
std::string TeacherService::findManagedClass(const Teacher& teacher) const {
    auto names = listManagedClasses(teacher);
    return names.front();
}

// 返回所辖全部班级的学生；支持一个教师管理多个班级
std::vector<StudentRecord> TeacherService::listStudents(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));
    std::vector<std::string> ids;

    for (const auto& c : classes) {
        if (c.getTeacherId() != teacher.getAccount()) continue;

        const auto& list = c.getStudents();
        ids.insert(ids.end(), list.begin(), list.end());
    }

    // 多个班级可能有重复学号，先排序再去重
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

// 单条录入/修改成绩：学生必须在本班，课程号必须存在，分数由 Score 校验 0-100
void TeacherService::inputScore(const Teacher& teacher,
                                const std::string& studentId,
                                const std::string& courseId,
                                double value) {
    requireRole(teacher, Role::TEACHER);

    if (!isStudentInManagedClass(teacher, studentId)) {
        throw SmsException("该学生不在你所辖班级");
    }

    // 单条录入也必须校验课程号存在，避免写进无效课程
    if (!courseExists(courseId)) {
        throw SmsException("课程号不存在: " + courseId);
    }

    Score newScore(studentId, courseId, value);

    auto scores = FileManager::loadAll<Score>(path("scores.txt"));
    bool found = false;

    // 已存在该学生该课程成绩则修改，否则新增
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

// 课程号 -> 课程名；查不到时返回课程号兜底，避免显示空
std::string TeacherService::getCourseName(const std::string& courseId) const {
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    for (const auto& sub : subjects) {
        if (sub.getCourseId() == courseId) {
            return sub.getName();
        }
    }
    return courseId;
}

// 总分/绩点排名：先聚合，再排序，最后由 GradeRule 统一赋并列名次
std::vector<StudentTotalRank> TeacherService::getTotalRank(
    const Teacher& teacher, bool ascending) const {
    requireRole(teacher, Role::TEACHER);

    auto students = listStudents(teacher);
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    // 先以本班全体学生为基底，没成绩的学生总分/绩点为 0
    std::map<std::string, StudentTotalRank> table;
    for (const auto& s : students) {
        StudentTotalRank item;
        item.studentId = s.studentId;
        item.name = s.name;
        table[s.studentId] = item;
    }

    for (const auto& sc : scores) {
        auto it = table.find(sc.getStudentId());
        if (it == table.end()) continue;   // 非本班成绩忽略

        it->second.total += sc.getValue();
        it->second.count += 1;
    }

    std::vector<StudentTotalRank> result;
    for (auto& kv : table) {
        auto& item = kv.second;
        const double avg = item.count > 0 ? item.total / item.count : 0.0;
        item.gpa = GradeRule::toGpa(avg);
        result.push_back(item);
    }

    // 先按总分排序；同分再按学号稳定排序
    std::stable_sort(result.begin(), result.end(),
              [ascending](const StudentTotalRank& a, const StudentTotalRank& b) {
                  if (a.total != b.total) {
                      return ascending ? a.total < b.total : a.total > b.total;
                  }
                  return a.studentId < b.studentId;
              });

    // GradeRule::rankOf 按分数高者靠前赋名次；
    // 升序时传 -total，让低分排前面，同时仍保持同分并列 1,2,2,4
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

// 单科排名：本班全员参与，缺考/未录入按 0 分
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

    // 先以本班全员为基底，没成绩的学生分数为 0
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

    // 同总分排名：升序传负分，由 GradeRule 统一处理并列名次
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

// 班级统计：按课程号分组，本班全员参与，缺考按 0 分
std::vector<CourseStat> TeacherService::getClassStats(
    const Teacher& teacher) const {
    requireRole(teacher, Role::TEACHER);

    auto students = listStudents(teacher);
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    auto scores = FileManager::loadAll<Score>(path("scores.txt"));

    // (学号, 课程号) -> 分数，方便 O(log n) 查询
    std::map<std::pair<std::string, std::string>, double> scoreMap;
    for (const auto& sc : scores) {
        scoreMap[{sc.getStudentId(), sc.getCourseId()}] = sc.getValue();
    }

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
            if (it != scoreMap.end()) v = it->second;   // 缺考保持 0 分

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

// 导出班级数据：自动建目录，各表格按 VS Code 等宽字体对齐
bool TeacherService::exportClassData(const Teacher& teacher,
                                     const std::string& outPath) const {
    requireRole(teacher, Role::TEACHER);

    // 目录不存在时自动创建；创建失败才报错
    std::filesystem::path p(outPath);
    if (p.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
        if (!std::filesystem::exists(p.parent_path(), ec)) {
            throw SmsException("无法创建导出目录: " + p.parent_path().string());
        }
    }

    auto classNames = listManagedClasses(teacher);
    std::string classText;
    for (std::size_t i = 0; i < classNames.size(); ++i) {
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

    std::vector<std::string> lines;
    lines.push_back("班级：" + classText);

    auto appendTable = [&lines](const std::vector<std::string>& headers,
                                const std::vector<std::vector<std::string>>& rows) {
        auto table = formatTable(headers, rows);
        lines.insert(lines.end(), table.begin(), table.end());
    };

    lines.push_back("");
    lines.push_back("===== 学生信息 =====");
    std::vector<std::vector<std::string>> studentRows;
    for (const auto& s : students) {
        studentRows.push_back({s.studentId, s.name, s.gender, s.grade, s.phone});
    }
    appendTable({"学号", "姓名", "性别", "年级", "电话"}, studentRows);

    lines.push_back("");
    lines.push_back("===== 全科成绩单（缺考按0分计） =====");
    std::vector<std::vector<std::string>> scoreRows;
    for (const auto& s : students) {
        for (const auto& sub : subjects) {
            double v = 0.0;
            auto it = scoreMap.find({s.studentId, sub.getCourseId()});
            if (it != scoreMap.end()) v = it->second;
            scoreRows.push_back({s.studentId, s.name, sub.getCourseId(),
                                 sub.getName(), formatFixed(v, 2)});
        }
    }
    appendTable({"学号", "姓名", "课程号", "课程名", "分数"}, scoreRows);

    lines.push_back("");
    lines.push_back("===== 总分/绩点排名 =====");
    auto ranks = getTotalRank(teacher, false);
    std::vector<std::vector<std::string>> rankRows;
    for (const auto& r : ranks) {
        rankRows.push_back({std::to_string(r.rank), r.studentId, r.name,
                            formatFixed(r.total, 2), formatFixed(r.gpa, 1)});
    }
    appendTable({"名次", "学号", "姓名", "总分", "绩点"}, rankRows);

    lines.push_back("");
    lines.push_back("===== 单科排名表 =====");
    for (const auto& sub : subjects) {
        lines.push_back("课程：" + sub.getCourseId() + " " + sub.getName());
        auto courseRanks = getCourseRank(teacher, sub.getCourseId(), false);
        std::vector<std::vector<std::string>> courseRows;
        for (const auto& r : courseRanks) {
            courseRows.push_back({std::to_string(r.rank), r.studentId, r.name,
                                  formatFixed(r.score, 2)});
        }
        appendTable({"名次", "学号", "姓名", "分数"}, courseRows);
        lines.push_back("");
    }

    lines.push_back("===== 班级统计（缺考按0分计） =====");
    auto stats = getClassStats(teacher);
    std::vector<std::vector<std::string>> statRows;
    for (const auto& st : stats) {
        statRows.push_back({st.courseId, st.courseName, std::to_string(st.count),
                            formatFixed(st.avg, 2), formatFixed(st.maxScore, 2),
                            formatFixed(st.minScore, 2),
                            std::to_string(st.passCount),
                            std::to_string(st.failCount),
                            formatFixed(st.passRate, 2) + "%"});
    }
    appendTable({"课程号", "课程名", "人数", "平均分", "最高分", "最低分",
                 "及格", "不及格", "及格率"}, statRows);

    FileManager::writeLines(outPath, lines);

    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "导出班级数据", outPath);
    return true;
}

// 模糊检索本班学生：学号或姓名包含关键字即可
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

// 编辑本班学生信息：只允许改姓名/性别/年级/电话，不在这里改班级关系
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

// 单独验证原密码：给菜单层提前校验用，避免原密码错了还让用户白输新密码
void TeacherService::verifyPassword(const Teacher& teacher,
                                    const std::string& rawPassword) const {
    requireRole(teacher, Role::TEACHER);

    if (!teacher.checkPassword(rawPassword)) {
        throw SmsException("原密码错误");
    }
}

// 修改密码：业务层再次验证原密码兜底；通过 UserManager 统一落盘
void TeacherService::changePassword(Teacher& teacher,
                                    const std::string& oldRawPassword,
                                    const std::string& newRawPassword) {
    requireRole(teacher, Role::TEACHER);

    if (!teacher.checkPassword(oldRawPassword)) {
        throw SmsException("原密码错误");
    }
    if (newRawPassword.empty()) {
        throw SmsException("新密码不能为空");
    }

    // 修改内存中的教师对象，再让 UserManager 统一保存 users.txt
    teacher.changePassword(newRawPassword);
    users_.save();

    // 日志只记操作，不记录密码明文
    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "修改密码", "");
}

} // namespace sms