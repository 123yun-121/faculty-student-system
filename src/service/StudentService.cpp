#include "sms/StudentService.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/GradeRule.h"
#include "sms/LogManager.h"
#include "sms/Score.h"
#include "sms/Student.h"
#include "sms/StudentRecord.h"
#include "sms/Subject.h"
#include "sms/Table.h"
#include "sms/User.h"
#include "sms/UserManager.h"
#include "sms/common.h"

namespace sms {
namespace {

std::string formatScore(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value;
    return oss.str();
}

// 课程号 -> 课程名；查不到就原样返回课程号
std::string courseName(const std::vector<Subject>& subjects,
                       const std::string& courseId) {
    for (const auto& s : subjects) {
        if (s.getCourseId() == courseId) {
            return s.getName();
        }
    }
    return courseId;
}

// 班级成员学号（含本人），按组长要求以学号升序排列；未分班时只含自己
std::vector<std::string> classmatesOf(const std::vector<ClassInfo>& classes,
                                      const std::string& studentId) {
    for (const auto& c : classes) {
        const auto& members = c.getStudents();
        if (std::find(members.begin(), members.end(), studentId) != members.end()) {
            std::vector<std::string> result = members;
            std::sort(result.begin(), result.end());
            return result;
        }
    }
    return {studentId};
}

// 单个学生的成绩汇总：总分、平均分、总绩点
// 总绩点按所有课程的算平均分后再套四级制，不按单科逐门计算
struct ScoreSummary {
    double total = 0.0;
    double average = 0.0;
    double gpa = 0.0;
    int count = 0;
};

ScoreSummary summarize(const std::vector<Score>& scores,
                       const std::string& studentId) {
    ScoreSummary s;
    for (const auto& sc : scores) {
        if (sc.getStudentId() != studentId) {
            continue;
        }
        s.total += sc.getValue();
        ++s.count;
    }
    if (s.count > 0) {
        s.average = s.total / s.count;
        s.gpa = GradeRule::toGpa(s.average);
    }
    return s;
}

// 班级内总分/平均分名次（同分并列 1,2,2,4），与 classmates 下标一一对齐
struct RankPair {
    int total = 1;
    int average = 1;
};

std::vector<RankPair> classRanks(const std::vector<Score>& scores,
                                 const std::vector<std::string>& classmates) {
    std::vector<double> totals;
    std::vector<double> averages;
    for (const auto& mate : classmates) {
        const ScoreSummary s = summarize(scores, mate);
        totals.push_back(s.total);
        averages.push_back(s.average);
    }
    const std::vector<int> totalRank = GradeRule::rankOf(totals);
    const std::vector<int> avgRank = GradeRule::rankOf(averages);
    std::vector<RankPair> result;
    for (std::size_t i = 0; i < classmates.size(); ++i) {
        result.push_back({totalRank[i], avgRank[i]});
    }
    return result;
}

std::vector<Subject> loadSubjects(const std::string& dataDir) {
    return FileManager::loadAll<Subject>(dataDir + "/subjects.txt");
}

std::vector<Score> loadScores(const std::string& dataDir) {
    return FileManager::loadAll<Score>(dataDir + "/scores.txt");
}

std::vector<ClassInfo> loadClasses(const std::string& dataDir) {
    return FileManager::loadAll<ClassInfo>(dataDir + "/classes.txt");
}

std::vector<StudentRecord> loadStudentRecords(const std::string& dataDir) {
    return FileManager::loadAll<StudentRecord>(dataDir + "/students.txt");
}

// 找到某学生所在班级名；不在任何班级时返回空串
std::string classNameOf(const std::vector<ClassInfo>& classes,
                        const std::string& studentId) {
    for (const auto& c : classes) {
        const auto& members = c.getStudents();
        if (std::find(members.begin(), members.end(), studentId) != members.end()) {
            return c.getName();
        }
    }
    return "";
}

} // namespace

StudentService::StudentService(UserManager& users, std::string dataDir,
                               std::string exportDir)
    : users_(users),
      dataDir_(std::move(dataDir)),
      exportDir_(std::move(exportDir)) {}

std::string StudentService::studentIdOf(const User& student) {
    // 从 users.txt 登录得到的对象只有账号信息，业务字段为空；
    // students.txt / scores.txt 均以 account 作为学号关联（示例数据里两者相同）。
    return student.getAccount();
}

std::vector<std::string> StudentService::getInfo(const User& student) const {
    requireRole(student, Role::STUDENT);

    const std::string sid = studentIdOf(student);
    const std::string className = classNameOf(loadClasses(dataDir_), sid);

    // 业务资料在 students.txt（StudentRecord），不在登录对象里
    bool found = false;
    StudentRecord record;
    for (const auto& r : loadStudentRecords(dataDir_)) {
        if (r.studentId == sid) {
            record = r;
            found = true;
            break;
        }
    }
    if (!found) {
        throw SmsException("未找到学生资料：" + sid);
    }

    std::vector<std::string> result;
    result.push_back("学号：" + record.studentId);
    result.push_back("姓名：" + record.name);
    result.push_back("性别：" + record.gender);
    result.push_back("年级：" + record.grade);
    result.push_back("班级：" + className);
    result.push_back("联系方式：" + record.phone);

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查看个人信息");
    return result;
}

std::vector<std::string> StudentService::getScores(const User& student,
                                                   const std::string& courseId) const {
    requireRole(student, Role::STUDENT);
    const std::string sid = studentIdOf(student);
    const auto subjects = loadSubjects(dataDir_);

    std::vector<std::vector<std::string>> rows;
    double total = 0.0;
    int count = 0;
    for (const auto& score : loadScores(dataDir_)) {
        if (score.getStudentId() != sid) {
            continue;
        }
        if (!courseId.empty() && score.getCourseId() != courseId) {
            continue;
        }

        rows.push_back({score.getCourseId(),
                        courseName(subjects, score.getCourseId()),
                        formatScore(score.getValue())});
        total += score.getValue();
        ++count;
    }

    std::vector<std::string> result;
    auto table = formatTable({"课程号", "课程名", "分数"}, rows);
    if (table.empty()) {
        result.push_back("（暂无成绩）");
    } else {
        result.insert(result.end(), table.begin(), table.end());
    }
    result.push_back("------------------------------");
    result.push_back("总分：" + formatScore(total));
    result.push_back("平均分：" + formatScore(count ? total / count : 0.0));
    result.push_back("科目数：" + std::to_string(count));

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查询成绩", courseId.empty() ? "全部科目" : courseId);
    return result;
}

std::vector<std::string> StudentService::getRank(const User& student) const {
    requireRole(student, Role::STUDENT);
    const std::string sid = studentIdOf(student);

    const auto classes = loadClasses(dataDir_);
    const auto scores = loadScores(dataDir_);
    const auto subjects = loadSubjects(dataDir_);

    // 同班同学（含本人），按学号升序；未分班时只算自己
    const std::vector<std::string> classmates = classmatesOf(classes, sid);
    const std::vector<RankPair> ranks = classRanks(scores, classmates);

    auto myIndex = [&]() -> std::size_t {
        for (std::size_t i = 0; i < classmates.size(); ++i) {
            if (classmates[i] == sid) {
                return i;
            }
        }
        return 0;
    };
    const std::size_t self = myIndex();
    const ScoreSummary mine = summarize(scores, sid);

    std::vector<std::string> result;
    result.push_back("班级排名（共 " + std::to_string(classmates.size()) + " 人）");
    result.push_back("总分排名：第 " + std::to_string(ranks[self].total) + " 名");
    result.push_back("平均分排名：第 " + std::to_string(ranks[self].average) + " 名");
    result.push_back("总绩点：" + formatScore(mine.gpa));
    result.push_back("------------------------------");
    result.push_back("单科排名（班级内）：");

    std::vector<std::vector<std::string>> courseRows;
    for (const auto& subject : subjects) {
        const std::string& cid = subject.getCourseId();
        std::vector<double> values;   // 与 classmates 一一对齐；缺考按 0 计
        for (const auto& mate : classmates) {
            double value = 0.0;
            for (const auto& sc : scores) {
                if (sc.getStudentId() == mate && sc.getCourseId() == cid) {
                    value = sc.getValue();
                    break;
                }
            }
            values.push_back(value);
        }
        const std::vector<int> courseRanks = GradeRule::rankOf(values);
        courseRows.push_back({subject.getName(),
                              std::to_string(courseRanks[self]),
                              formatScore(values[self])});
    }
    auto courseTable = formatTable({"课程", "名次", "分数"}, courseRows);
    if (courseTable.empty()) {
        result.push_back("（暂无科目）");
    } else {
        result.insert(result.end(), courseTable.begin(), courseTable.end());
    }

    // 全班排名一览：按学号升序，同分并列名次（组长 12-16 确认）
    result.push_back("------------------------------");
    result.push_back("全班排名一览（按学号）：");
    std::vector<std::vector<std::string>> rankRows;
    for (std::size_t i = 0; i < classmates.size(); ++i) {
        const ScoreSummary s = summarize(scores, classmates[i]);
        rankRows.push_back({classmates[i], formatScore(s.total),
                            std::to_string(ranks[i].total),
                            formatScore(s.average),
                            std::to_string(ranks[i].average)});
    }
    auto rankTable = formatTable(
        {"学号", "总分", "总分排名", "平均分", "平均分排名"}, rankRows);
    result.insert(result.end(), rankTable.begin(), rankTable.end());

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查看排名");
    return result;
}

std::string StudentService::exportReport(const User& student,
                                         const std::string& courseId) const {
    requireRole(student, Role::STUDENT);
    const std::string sid = studentIdOf(student);
    const auto subjects = loadSubjects(dataDir_);
    const auto scores = loadScores(dataDir_);
    const auto classes = loadClasses(dataDir_);
    const std::string className = classNameOf(classes, sid);

    // 姓名在 students.txt 里，登录对象上为空
    std::string name;
    for (const auto& r : loadStudentRecords(dataDir_)) {
        if (r.studentId == sid) {
            name = r.name;
            break;
        }
    }

    // 班级名次（按组长 12-16 确认：班级内、同分并列）
    // 组长 12-16 追加意见：单科导出时汇总行排名须按该科算，不能沿用全科名次
    const std::vector<std::string> classmates = classmatesOf(classes, sid);
    std::size_t self = 0;
    for (std::size_t i = 0; i < classmates.size(); ++i) {
        if (classmates[i] == sid) {
            self = i;
            break;
        }
    }

    int rankTotal = 1;
    int rankAverage = 1;
    if (courseId.empty()) {
        // 全科导出：总分 / 平均分名次
        const std::vector<RankPair> ranks = classRanks(scores, classmates);
        rankTotal = ranks[self].total;
        rankAverage = ranks[self].average;
    } else {
        // 单科导出：只比较同学们这一科的成绩，缺考按 0 计
        // 单科仅一门，总分名次与平均分名次相同，均为该科名次
        std::vector<double> values;
        values.reserve(classmates.size());
        for (const auto& mate : classmates) {
            double value = 0.0;
            for (const auto& sc : scores) {
                if (sc.getStudentId() == mate && sc.getCourseId() == courseId) {
                    value = sc.getValue();
                    break;
                }
            }
            values.push_back(value);
        }
        const std::vector<int> one = GradeRule::rankOf(values);
        rankTotal = one[self];
        rankAverage = one[self];
    }

    // 按课程号升序输出，保证顺序稳定（组长要求按学号顺序，这里同一学号按课程号排序）
    std::vector<Score> mine;
    for (const auto& sc : scores) {
        if (sc.getStudentId() != sid) {
            continue;
        }
        if (!courseId.empty() && sc.getCourseId() != courseId) {
            continue;
        }
        mine.push_back(sc);
    }
    std::sort(mine.begin(), mine.end(), [](const Score& a, const Score& b) {
        return a.getCourseId() < b.getCourseId();
    });

    // 采用竖排报表而非固定列宽表格：
    // 不同查看器的等宽字体对中文宽度处理不一致，靠空格补齐容易错位；
    // 每项单独成行后，任何字体和窗口宽度下都不会“歪”。
    // 课程行字段：学号、姓名、班级、课程号、课程名、分数；
    // 总绩点在汇总里按所有课程的平均分统一换算，不显示单科绩点。
    std::vector<std::string> lines;
    lines.push_back("个人成绩报表");
    lines.push_back("==============================");
    lines.push_back("");
    lines.push_back("学号：" + sid);
    lines.push_back("姓名：" + name);
    lines.push_back("班级：" + className);
    lines.push_back("");
    lines.push_back("课程成绩");
    lines.push_back("------------------------------");

    double total = 0.0;
    if (mine.empty()) {
        lines.push_back("（暂无成绩）");
    } else {
        int index = 1;
        for (const auto& sc : mine) {
            lines.push_back(std::to_string(index++) + ". " +
                            sc.getCourseId() + " " +
                            courseName(subjects, sc.getCourseId()));
            lines.push_back("   分数：" + formatScore(sc.getValue()));
            total += sc.getValue();
        }
    }

    const int count = static_cast<int>(mine.size());
    const double average = count ? total / count : 0.0;
    // 总绩点按该生全部课程的平均分换算，单科筛选导出时也不变成“单科绩点”
    const double gpa = summarize(scores, sid).gpa;

    lines.push_back("------------------------------");
    lines.push_back("");
    lines.push_back("汇总");
    lines.push_back("总分：" + formatScore(total));
    lines.push_back("平均分：" + formatScore(average));
    lines.push_back("总绩点：" + formatScore(gpa));
    lines.push_back("班级总分排名：" + std::to_string(rankTotal));
    lines.push_back("班级平均分排名：" + std::to_string(rankAverage));

    std::filesystem::create_directories(exportDir_);
    const std::string file = exportDir_ + "/report_" + sid +
                             (courseId.empty() ? "" : "_" + courseId) + ".txt";
    FileManager::writeLines(file, lines);

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "导出成绩报表", file);
    return file;
}

bool StudentService::changePassword(User& student, const std::string& oldPwd,
                                    const std::string& newPwd) {
    requireRole(student, Role::STUDENT);
    if (!student.checkPassword(oldPwd)) {
        throw SmsException("原密码错误");
    }
    if (newPwd.empty()) {
        throw SmsException("新密码不能为空");
    }

    student.changePassword(newPwd);
    users_.save();
    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "修改密码");
    return true;
}

std::vector<std::string> StudentService::getLoginRecords(const User& student) const {
    requireRole(student, Role::STUDENT);

    std::vector<std::string> result;
    for (const auto& line : LogManager::instance().query(student.getAccount())) {
        // 行格式：时间|账号|角色|操作|详情
        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> parts;
        while (std::getline(ss, token, '|')) {
            parts.push_back(token);
        }
        if (parts.size() >= 4 && (parts[3] == "登录" || parts[3] == "登出")) {
            result.push_back(line);
        }
    }

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查看登录记录");
    return result;
}

} // namespace sms
