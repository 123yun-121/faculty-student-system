#include "sms/ImportService.h"

#include <algorithm>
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

namespace {

// 按 '|' 切分一行：学号|课程号|分数
std::vector<std::string> split(const std::string& line, char delim = '|') {
    std::vector<std::string> parts;
    std::string item;
    std::stringstream ss(line);

    while (std::getline(ss, item, delim)) {
        parts.push_back(item);
    }
    return parts;
}

} // namespace

ImportService::ImportService(std::string dataDir)
    : dataDir_(std::move(dataDir)) {}

std::string ImportService::path(const std::string& file) const {
    return dataDir_ + "/" + file;
}

// 检查学号是否属于当前教师所辖班级
bool ImportService::isStudentInManagedClass(
    const Teacher& teacher, const std::string& studentId) const {
    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));

    for (const auto& c : classes) {
        if (c.getTeacherId() != teacher.getAccount()) continue;

        const auto& ids = c.getStudents();
        return std::find(ids.begin(), ids.end(), studentId) != ids.end();
    }
    return false;
}

// 检查课程号是否存在于 subjects.txt
bool ImportService::courseExists(const std::string& courseId) const {
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));

    for (const auto& sub : subjects) {
        if (sub.getCourseId() == courseId) return true;
    }
    return false;
}

int ImportService::importScoresFromTxt(const Teacher& teacher,
                                       const std::string& filePath) {
    requireRole(teacher, Role::TEACHER);

    auto lines = FileManager::readLines(filePath);
    if (lines.empty()) {
        throw SmsException("导入文件为空或不存在: " + filePath);
    }

    auto scores = FileManager::loadAll<Score>(path("scores.txt"));
    int imported = 0;

    // 先逐行校验并更新内存中的 scores；任一行失败直接抛异常，不写文件
    for (size_t i = 0; i < lines.size(); ++i) {
        auto fields = split(lines[i]);

        if (fields.size() != 3) {
            throw SmsException("第" + std::to_string(i + 1) +
                               "行格式错误，应为 学号|课程号|分数");
        }

        const std::string& sid = fields[0];
        const std::string& cid = fields[1];
        const std::string& valueText = fields[2];

        double value = 0.0;
        try {
            size_t pos = 0;
            value = std::stod(valueText, &pos);
            if (pos != valueText.size()) {
                throw SmsException("第" + std::to_string(i + 1) +
                                   "行分数含有非法字符");
            }
        } catch (const SmsException&) {
            throw;
        } catch (...) {
            throw SmsException("第" + std::to_string(i + 1) +
                               "行分数不是合法数字");
        }

        if (!isStudentInManagedClass(teacher, sid)) {
            throw SmsException("第" + std::to_string(i + 1) +
                               "行学生不在你所辖班级: " + sid);
        }

        if (!courseExists(cid)) {
            throw SmsException("第" + std::to_string(i + 1) +
                               "行课程号不存在: " + cid);
        }

        // Score 内部校验 0-100
        Score newScore(sid, cid, value);

        bool found = false;
        for (auto& s : scores) {
            if (s.getStudentId() == sid && s.getCourseId() == cid) {
                s.setValue(value);
                found = true;
                break;
            }
        }
        if (!found) scores.push_back(newScore);

        imported++;
    }

    // 全部校验通过后统一写回，避免半导入状态
    std::vector<std::string> out;
    out.reserve(scores.size());
    for (const auto& s : scores) out.push_back(s.serialize());
    FileManager::writeLines(path("scores.txt"), out);

    LogManager::instance().record(
        teacher.getAccount(), teacher.roleName(), "批量导入成绩",
        filePath + "，共" + std::to_string(imported) + "条");

    return imported;
}

} // namespace sms