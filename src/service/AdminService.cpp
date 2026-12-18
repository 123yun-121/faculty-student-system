#include "sms/AdminService.h"

#include <algorithm>
#include <iomanip>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>

#include "sms/Admin.h"
#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/LogManager.h"
#include "sms/Score.h"
#include "sms/Student.h"
#include "sms/StudentRecord.h"
#include "sms/Subject.h"
#include "sms/Table.h"
#include "sms/Teacher.h"
#include "sms/TeacherRecord.h"
#include "sms/User.h"
#include "sms/UserManager.h"
#include "sms/common.h"

namespace sms {
//工具函数
namespace {
//集中管理数据
const std::vector<std::string> kDataFiles = {
    "users.txt", "students.txt", "teachers.txt", "scores.txt",
    "classes.txt", "subjects.txt"};
//批量导入文件时按|拆分，主要用于9：批量导入
std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);//字符串流对象
    std::string token;
    while (std::getline(ss, token, '|')) {//遇到|就把ss阶段一次放入token中
        parts.push_back(token);
    }
    return parts;
}
//五组load/save函数：对资料进行读取和保存
std::vector<StudentRecord> loadStudents(const std::string& dataDir) {
    return FileManager::loadAll<StudentRecord>(dataDir + "/students.txt");
}//FileManager的模板函数：加载txt文件，把对象装入vector容器student record

void saveStudents(const std::string& dataDir,
                  const std::vector<StudentRecord>& records) {
    std::vector<std::string> lines;
    lines.reserve(records.size());//预留容量
    for (const auto& record : records) {
        lines.push_back(record.serialize());
    }
    FileManager::writeLines(dataDir + "/students.txt", lines);
}//把传入的vector对象转换成txt字符串

std::vector<TeacherRecord> loadTeachers(const std::string& dataDir) {
    return FileManager::loadAll<TeacherRecord>(dataDir + "/teachers.txt");
}

void saveTeachers(const std::string& dataDir,
                  const std::vector<TeacherRecord>& records) {
    std::vector<std::string> lines;
    lines.reserve(records.size());
    for (const auto& record : records) {
        lines.push_back(record.serialize());
    }
    FileManager::writeLines(dataDir + "/teachers.txt", lines);
}

std::vector<Score> loadScores(const std::string& dataDir) {
    return FileManager::loadAll<Score>(dataDir + "/scores.txt");
}

void saveScores(const std::string& dataDir, const std::vector<Score>& scores) {
    std::vector<std::string> lines;
    lines.reserve(scores.size());
    for (const auto& score : scores) {
        lines.push_back(score.serialize());
    }
    FileManager::writeLines(dataDir + "/scores.txt", lines);
}

std::vector<ClassInfo> loadClasses(const std::string& dataDir) {
    return FileManager::loadAll<ClassInfo>(dataDir + "/classes.txt");
}

void saveClasses(const std::string& dataDir,
                 const std::vector<ClassInfo>& classes) {
    std::vector<std::string> lines;
    lines.reserve(classes.size());
    for (const auto& item : classes) {
        lines.push_back(item.serialize());
    }
    FileManager::writeLines(dataDir + "/classes.txt", lines);
}

std::vector<Subject> loadSubjects(const std::string& dataDir) {
    return FileManager::loadAll<Subject>(dataDir + "/subjects.txt");
}

void saveSubjects(const std::string& dataDir,
                  const std::vector<Subject>& subjects) {
    std::vector<std::string> lines;
    lines.reserve(subjects.size());
    for (const auto& subject : subjects) {
        lines.push_back(subject.serialize());
    }
    FileManager::writeLines(dataDir + "/subjects.txt", lines);
}
//查找函数：
int findStudent(const std::vector<StudentRecord>& records,
                const std::string& studentId) {
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (records[i].studentId == studentId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int findTeacher(const std::vector<TeacherRecord>& records,
                const std::string& teacherId) {
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (records[i].teacherId == teacherId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int findClass(const std::vector<ClassInfo>& classes,
              const std::string& className) {
    for (std::size_t i = 0; i < classes.size(); ++i) {
        if (classes[i].getName() == className) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int findSubjectById(const std::vector<Subject>& subjects,
                    const std::string& courseId) {
    for (std::size_t i = 0; i < subjects.size(); ++i) {
        if (subjects[i].getCourseId() == courseId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int findSubjectByName(const std::vector<Subject>& subjects,
                      const std::string& name) {
    for (std::size_t i = 0; i < subjects.size(); ++i) {
        if (subjects[i].getName() == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}
//遍历判断账号是否已经存在
bool userExists(const UserManager& users, const std::string& account) {
    for (const auto& user : users.getAll()) {
        if (user->getAccount() == account) {
            return true;
        }
    }
    return false;
}
//修改资料后同步内存中的派生对象
User* findUser(UserManager& users, const std::string& account) {
    for (const auto& user : users.getAll()) {
        if (user->getAccount() == account) {
            return user.get();
        }
    }
    return nullptr;
}
//显示操作成功/失败
std::string batchSummary(int success, int failed) {
    return "成功 " + std::to_string(success) + " 条，失败 " +
           std::to_string(failed) + " 条";
}
//控制成绩显示的小数点位数
std::string formatScore(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value;
    return oss.str();
}

} // namespace
//构造函数和权限
AdminService::AdminService(UserManager& users,
                           std::string dataDir,
                           std::string backupDir)
    : users_(users),
      dataDir_(std::move(dataDir)),
      backupDir_(std::move(backupDir)) {}

void AdminService::requireAdmin(const User& admin) const {
    requireRole(admin, Role::ADMIN);
}


//1.查看所有账号
std::vector<std::string> AdminService::listUsers(const User& admin) const {
    requireAdmin(admin);//权限检测

    std::vector<std::vector<std::string>> rows;
    for (const auto& user : users_.getAll()) {
        rows.push_back({user->getAccount(), user->roleName(),
                        user->isEnabled() ? "启用" : "禁用"});
    }
    return formatTable({"账号", "角色", "状态"}, rows);//以表格形式返回
}


//2.3.4.新增账号
bool AdminService::addStudent(const User& admin,
                              const std::string& studentId,
                              const std::string& rawPassword,
                              const std::string& name,
                              const std::string& gender,
                              const std::string& grade,
                              const std::string& phone) {
    requireAdmin(admin);

    if (studentId.empty()) {
        throw SmsException("学号不能为空");
    }
    if (rawPassword.empty()) {
        throw SmsException("初始密码不能为空");
    }

    auto students = loadStudents(dataDir_);
    if (findStudent(students, studentId) >= 0 || userExists(users_, studentId)) {
        return false;
    }//创建student类派生对象

    auto student = std::make_unique<Student>(studentId, rawPassword, studentId,
                                             name, gender, grade, "", phone);
    if (!users_.addUser(std::move(student))) {
        return false;//加入账号管理器
    }//调用智能指针保存账号

    students.push_back(StudentRecord{studentId, name, gender, grade, phone});
    try {
        saveStudents(dataDir_, students);
    } catch (...) {
        users_.deleteUser(studentId);
        throw;
    }//创建studentrecord保存资料与异常处理

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员新增学生", studentId);//记录日志
    return true;
}

bool AdminService::addTeacher(const User& admin,
                              const std::string& teacherId,
                              const std::string& rawPassword,
                              const std::string& name,
                              const std::string& phone) {
    requireAdmin(admin);

    if (teacherId.empty()) {
        throw SmsException("工号不能为空");
    }
    if (rawPassword.empty()) {
        throw SmsException("初始密码不能为空");
    }

    auto teachers = loadTeachers(dataDir_);
    if (findTeacher(teachers, teacherId) >= 0 || userExists(users_, teacherId)) {
        return false;
    }

    auto teacher = std::make_unique<Teacher>(teacherId, rawPassword, teacherId,
                                             name, phone, "");
    if (!users_.addUser(std::move(teacher))) {
        return false;
    }

    teachers.push_back(TeacherRecord{teacherId, name, phone});
    try {
        saveTeachers(dataDir_, teachers);
    } catch (...) {
        users_.deleteUser(teacherId);
        throw;
    }

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员新增教师", teacherId);
    return true;
}

bool AdminService::addAdmin(const User& admin,
                            const std::string& account,
                            const std::string& rawPassword) {
    requireAdmin(admin);

    if (account.empty() || rawPassword.empty()) {
        throw SmsException("账号和密码不能为空");
    }

    auto newAdmin = std::make_unique<Admin>(account, rawPassword);
    if (!users_.addUser(std::move(newAdmin))) {
        return false;
    }

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员新增管理员", account);
    return true;
}


//5.删除用户
bool AdminService::deleteUser(const User& admin, const std::string& account) {
    requireAdmin(admin);

    if (account == admin.getAccount()) {
        throw SmsException("不能删除当前登录账号");
    }
    if (!users_.deleteUser(account)) {
        return false;
    }

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员删除账号", account);
    return true;
}


//6.启用/禁用账号
bool AdminService::setEnabled(const User& admin, const std::string& account,
                              bool enabled) {
    requireAdmin(admin);

    if (account == admin.getAccount() && !enabled) {
        throw SmsException("不能禁用当前登录账号");
    }
    if (!users_.setEnabled(account, enabled)) {
        return false;
    }

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  enabled ? "管理员启用账号" : "管理员禁用账号",
                                  account);
    return true;
}


//7.密码重置
bool AdminService::resetPassword(const User& admin, const std::string& account,
                                 const std::string& newRawPassword) {
    requireAdmin(admin);

    if (!users_.resetPassword(account, newRawPassword)) {
        return false;
    }

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员重置密码", account);
    return true;
}


//8.一次性重置密码：遍历用户，保存一次
bool AdminService::resetAllPasswords(const User& admin,
                                     const std::string& defaultRawPassword) {
    requireAdmin(admin);

    if (defaultRawPassword.empty()) {
        throw SmsException("默认密码不能为空");
    }

    for (const auto& user : users_.getAll()) {
        user->changePassword(defaultRawPassword);
    }
    users_.save();

    LogManager::instance().record(
        admin.getAccount(), admin.roleName(), "管理员重置全部密码",
        "账号数 " + std::to_string(users_.getAll().size()));
    return true;
}


//9.批量操作:新增，启用/禁用，删除
std::string AdminService::batchAddStudents(const User& admin,
                                           const std::string& path) {
    requireAdmin(admin);

    int success = 0;
    int failed = 0;
    for (const auto& line : FileManager::readLines(path)) {
        if (line.empty()) {
            continue;
        }//跳过空行

        const auto parts = split(line);
        if (parts.size() != 6) {
            ++failed;
            continue;
        }

        try {
            if (addStudent(admin, parts[0], parts[1], parts[2], parts[3],
                           parts[4], parts[5])) {
                ++success;
            } else {
                ++failed;
            }
        } catch (const SmsException&) {
            ++failed;
        }
    }

    const std::string summary = batchSummary(success, failed);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "批量导入学生", path + "，" + summary);
    return summary;
}

std::string AdminService::batchAddTeachers(const User& admin,
                                           const std::string& path) {
    requireAdmin(admin);

    int success = 0;
    int failed = 0;
    for (const auto& line : FileManager::readLines(path)) {
        if (line.empty()) {
            continue;
        }

        const auto parts = split(line);
        if (parts.size() != 4) {
            ++failed;
            continue;
        }

        try {
            if (addTeacher(admin, parts[0], parts[1], parts[2], parts[3])) {
                ++success;
            } else {
                ++failed;
            }
        } catch (const SmsException&) {
            ++failed;
        }
    }

    const std::string summary = batchSummary(success, failed);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "批量导入教师", path + "，" + summary);
    return summary;
}

std::string AdminService::batchSetEnabled(const User& admin,
                                          const std::string& path,
                                          bool enabled) {
    requireAdmin(admin);

    int success = 0;
    int failed = 0;
    for (const auto& account : FileManager::readLines(path)) {
        if (account.empty()) {
            continue;
        }
        if (account == admin.getAccount() && !enabled) {
            ++failed;
            continue;
        }
        if (users_.setEnabled(account, enabled)) {
            ++success;
        } else {
            ++failed;
        }
    }

    const std::string summary = batchSummary(success, failed);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  enabled ? "批量启用账号" : "批量禁用账号",
                                  path + "，" + summary);
    return summary;
}

std::string AdminService::batchDeleteUsers(const User& admin,
                                           const std::string& path) {
    requireAdmin(admin);

    int success = 0;
    int failed = 0;
    for (const auto& account : FileManager::readLines(path)) {
        if (account.empty()) {
            continue;
        }
        if (account == admin.getAccount()) {
            ++failed;
            continue;
        }
        if (users_.deleteUser(account)) {
            ++success;
        } else {
            ++failed;
        }
    }

    const std::string summary = batchSummary(success, failed);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "批量删除账号（仅账号）", path + "，" + summary);
    return summary;
}


//10.学生/教师资料管理：查看，修改，删除
std::vector<std::string> AdminService::listStudents(const User& admin) const {
    requireAdmin(admin);

    std::vector<std::vector<std::string>> rows;
    for (const auto& record : loadStudents(dataDir_)) {
        rows.push_back({record.studentId, record.name, record.gender,
                        record.grade, record.phone});
    }
    return formatTable({"学号", "姓名", "性别", "年级", "电话"}, rows);
}

std::vector<std::string> AdminService::listTeachers(const User& admin) const {
    requireAdmin(admin);

    std::vector<std::vector<std::string>> rows;
    for (const auto& record : loadTeachers(dataDir_)) {
        rows.push_back({record.teacherId, record.name, record.phone});
    }
    return formatTable({"工号", "姓名", "电话"}, rows);
}
//修改资料
bool AdminService::updateStudent(const User& admin, const std::string& studentId,
                                 const std::string& name,
                                 const std::string& gender,
                                 const std::string& grade,
                                 const std::string& phone) {
    requireAdmin(admin);

    auto students = loadStudents(dataDir_);
    const int index = findStudent(students, studentId);
    if (index < 0) {
        return false;
    }
//改资料
    students[static_cast<std::size_t>(index)].name = name;
    students[static_cast<std::size_t>(index)].gender = gender;
    students[static_cast<std::size_t>(index)].grade = grade;
    students[static_cast<std::size_t>(index)].phone = phone;
    saveStudents(dataDir_, students);//显式类型转换，将已经确认非负的 int 下标转换为无符号整数类型
//改对象
    if (User* user = findUser(users_, studentId)) {
        if (auto* student = dynamic_cast<Student*>(user)) {
            student->setName(name);
            student->setGender(gender);
            student->setGrade(grade);
            student->setPhone(phone);
        }
    }//把user类转换成student类，调用派生类特有函数

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员修改学生资料", studentId);
    return true;
}
//删除资料
bool AdminService::deleteStudent(const User& admin,
                                 const std::string& studentId) {
    requireAdmin(admin);

    if (studentId == admin.getAccount()) {
        throw SmsException("不能删除当前登录账号");
    }

    bool changed = false;

    auto students = loadStudents(dataDir_);
    const int index = findStudent(students, studentId);
    if (index >= 0) {
        students.erase(students.begin() + index);
        saveStudents(dataDir_, students);
        changed = true;
    }

    auto classes = loadClasses(dataDir_);
    bool classChanged = false;
    for (auto& item : classes) {
        if (item.removeStudent(studentId)) {
            classChanged = true;
        }
    }//遍历所有班级删除学生
    if (classChanged) {
        saveClasses(dataDir_, classes);
        changed = true;
    }

    auto scores = loadScores(dataDir_);
    const auto newEnd = std::remove_if(
        scores.begin(), scores.end(),
        [&studentId](const Score& score) {
            return score.getStudentId() == studentId;
        });
    if (newEnd != scores.end()) {
        scores.erase(newEnd, scores.end());
        saveScores(dataDir_, scores);
        changed = true;
    }

    if (users_.deleteUser(studentId)) {
        changed = true;
    }

    if (changed) {
        LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                      "管理员删除学生（账号/资料/成绩/班级）",
                                      studentId);
    }
    return changed;
}

bool AdminService::updateTeacher(const User& admin, const std::string& teacherId,
                                 const std::string& name,
                                 const std::string& phone) {
    requireAdmin(admin);

    auto teachers = loadTeachers(dataDir_);
    const int index = findTeacher(teachers, teacherId);
    if (index < 0) {
        return false;
    }

    teachers[static_cast<std::size_t>(index)].name = name;
    teachers[static_cast<std::size_t>(index)].phone = phone;
    saveTeachers(dataDir_, teachers);

    if (User* user = findUser(users_, teacherId)) {
        if (auto* teacher = dynamic_cast<Teacher*>(user)) {
            teacher->setName(name);
            teacher->setPhone(phone);
        }
    }

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员修改教师资料", teacherId);
    return true;
}

bool AdminService::deleteTeacher(const User& admin,
                                 const std::string& teacherId) {
    requireAdmin(admin);

    if (teacherId == admin.getAccount()) {
        throw SmsException("不能删除当前登录账号");
    }

    for (const auto& item : loadClasses(dataDir_)) {
        if (item.getTeacherId() == teacherId) {
            throw SmsException("该教师仍是班级班主任，请先更换班主任");
        }
    }

    auto teachers = loadTeachers(dataDir_);
    const int index = findTeacher(teachers, teacherId);
    bool changed = false;
    if (index >= 0) {
        teachers.erase(teachers.begin() + index);
        saveTeachers(dataDir_, teachers);
        changed = true;
    }
    if (users_.deleteUser(teacherId)) {
        changed = true;
    }

    if (changed) {
        LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                      "管理员删除教师（账号/资料）", teacherId);
    }
    return changed;
}


//11.成绩管理：筛选，新增/修改，删除
std::vector<std::string> AdminService::listScores(
    const User& admin, const std::string& studentId,
    const std::string& courseId) const {
    requireAdmin(admin);

    const auto subjects = loadSubjects(dataDir_);
    std::vector<std::vector<std::string>> rows;
    for (const auto& score : loadScores(dataDir_)) {
        if (!studentId.empty() && score.getStudentId() != studentId) {
            continue;
        }
        if (!courseId.empty() && score.getCourseId() != courseId) {
            continue;
        }

        std::string label = score.getCourseId();
        for (const auto& subject : subjects) {
            if (subject.getCourseId() == score.getCourseId()) {
                label += " (" + subject.getName() + ")";
                break;
            }
        }
        rows.push_back({score.getStudentId(), label,
                        formatScore(score.getValue())});
    }
    return formatTable({"学号", "课程", "分数"}, rows);
}

bool AdminService::setScore(const User& admin, const std::string& studentId,
                            const std::string& courseId, double value) {
    requireAdmin(admin);

    if (courseId.empty()) {
        throw SmsException("课程号不能为空");
    }
    if (findStudent(loadStudents(dataDir_), studentId) < 0) {
        throw SmsException("学生不存在：" + studentId);
    }
    if (findSubjectById(loadSubjects(dataDir_), courseId) < 0) {
        throw SmsException("课程不存在：" + courseId);
    }

    Score checked(studentId, courseId, value);//校验 0—100
    auto scores = loadScores(dataDir_);

    bool found = false;
    for (auto& score : scores) {
        if (score.getStudentId() == studentId &&
            score.getCourseId() == courseId) {
            score.setValue(value);
            found = true;
            break;
        }
    }//成绩不存在则新增
    if (!found) {
        scores.push_back(checked);
    }//存在则修改
    saveScores(dataDir_, scores);

    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员录入/修改成绩",
                                  studentId + " " + courseId);
    return true;
}

bool AdminService::deleteScore(const User& admin, const std::string& studentId,
                               const std::string& courseId) {
    requireAdmin(admin);

    auto scores = loadScores(dataDir_);
    const auto newEnd = std::remove_if(
        scores.begin(), scores.end(),
        [&studentId, &courseId](const Score& score) {
            return score.getStudentId() == studentId &&
                   score.getCourseId() == courseId;
        });
    if (newEnd == scores.end()) {
        return false;
    }

    scores.erase(newEnd, scores.end());
    saveScores(dataDir_, scores);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员删除成绩", studentId + " " + courseId);
    return true;
}


//12.班级管理：名单，增删，增删学生/老师
std::vector<std::string> AdminService::listClasses(const User& admin) const {
    requireAdmin(admin);

    std::vector<std::vector<std::string>> rows;
    for (const auto& item : loadClasses(dataDir_)) {
        std::string studentText;
        const auto& students = item.getStudents();
        for (std::size_t i = 0; i < students.size(); ++i) {
            if (i > 0) {
                studentText += ",";
            }
            studentText += students[i];
        }
        rows.push_back({item.getName(), item.getTeacherId(), studentText});
    }
    return formatTable({"班级", "班主任", "学生名单"}, rows);
}//遍历名单生成表格

bool AdminService::addClass(const User& admin, const std::string& className,
                            const std::string& teacherId) {
    requireAdmin(admin);

    if (className.empty()) {
        throw SmsException("班级名不能为空");
    }
    if (findTeacher(loadTeachers(dataDir_), teacherId) < 0) {
        throw SmsException("班主任不存在：" + teacherId);
    }

    auto classes = loadClasses(dataDir_);
    if (findClass(classes, className) >= 0) {
        return false;
    }

    classes.emplace_back(className, teacherId);
    saveClasses(dataDir_, classes);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员新增班级", className);
    return true;
}

bool AdminService::deleteClass(const User& admin, const std::string& className) {
    requireAdmin(admin);

    auto classes = loadClasses(dataDir_);
    const int index = findClass(classes, className);
    if (index < 0) {
        return false;
    }

    classes.erase(classes.begin() + index);
    saveClasses(dataDir_, classes);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员删除班级", className);
    return true;
}

bool AdminService::setClassTeacher(const User& admin,
                                   const std::string& className,
                                   const std::string& teacherId) {
    requireAdmin(admin);

    if (findTeacher(loadTeachers(dataDir_), teacherId) < 0) {
        throw SmsException("班主任不存在：" + teacherId);
    }

    auto classes = loadClasses(dataDir_);
    const int index = findClass(classes, className);
    if (index < 0) {
        return false;
    }

    classes[static_cast<std::size_t>(index)].setTeacherId(teacherId);
    saveClasses(dataDir_, classes);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员更换班主任",
                                  className + " -> " + teacherId);
    return true;
}

bool AdminService::addStudentToClass(const User& admin,
                                     const std::string& className,
                                     const std::string& studentId) {
    requireAdmin(admin);

    if (findStudent(loadStudents(dataDir_), studentId) < 0) {
        throw SmsException("学生不存在：" + studentId);
    }

    auto classes = loadClasses(dataDir_);
    const int index = findClass(classes, className);
    if (index < 0) {
        return false;
    }

    classes[static_cast<std::size_t>(index)].addStudent(studentId);//防止同一学生在班级重复出现
    saveClasses(dataDir_, classes);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员把学生加入班级",
                                  className + " " + studentId);
    return true;
}

bool AdminService::removeStudentFromClass(const User& admin,
                                          const std::string& className,
                                          const std::string& studentId) {
    requireAdmin(admin);

    auto classes = loadClasses(dataDir_);
    const int index = findClass(classes, className);
    if (index < 0) {
        return false;
    }

    if (!classes[static_cast<std::size_t>(index)].removeStudent(studentId)) {
        return false;
    }

    saveClasses(dataDir_, classes);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员把学生移出班级",
                                  className + " " + studentId);
    return true;
}


//13.课程管理：查看，新增，修改，删除
std::vector<std::string> AdminService::listSubjects(const User& admin) const {
    requireAdmin(admin);

    std::vector<std::vector<std::string>> rows;
    for (const auto& subject : loadSubjects(dataDir_)) {
        rows.push_back({subject.getCourseId(), subject.getName()});
    }
    return formatTable({"课程号", "课程名"}, rows);
}

bool AdminService::addSubject(const User& admin, const std::string& courseId,
                              const std::string& name) {
    requireAdmin(admin);

    if (courseId.empty() || name.empty()) {
        throw SmsException("课程号和课程名不能为空");
    }

    auto subjects = loadSubjects(dataDir_);
    if (findSubjectById(subjects, courseId) >= 0 ||
        findSubjectByName(subjects, name) >= 0) {
        return false;
    }

    subjects.emplace_back(courseId, name);
    saveSubjects(dataDir_, subjects);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员新增课程",
                                  courseId + " " + name);
    return true;
}

bool AdminService::renameSubject(const User& admin, const std::string& courseId,
                                 const std::string& newName) {
    requireAdmin(admin);

    if (newName.empty()) {
        throw SmsException("新课程名不能为空");
    }

    auto subjects = loadSubjects(dataDir_);
    const int index = findSubjectById(subjects, courseId);
    if (index < 0 || findSubjectByName(subjects, newName) >= 0) {
        return false;
    }

    const std::string oldName = subjects[static_cast<std::size_t>(index)].getName();
    subjects[static_cast<std::size_t>(index)].setName(newName);
    saveSubjects(dataDir_, subjects);

    // 成绩引用课程号，课程改名不影响 scores.txt
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员修改课程名",
                                  courseId + " " + oldName + " -> " + newName);
    return true;
}

bool AdminService::deleteSubject(const User& admin,
                                 const std::string& courseId) {
    requireAdmin(admin);

    for (const auto& score : loadScores(dataDir_)) {
        if (score.getCourseId() == courseId) {
            throw SmsException("该课程已有成绩，不能删除");
        }
    }

    auto subjects = loadSubjects(dataDir_);
    const int index = findSubjectById(subjects, courseId);
    if (index < 0) {
        return false;
    }

    subjects.erase(subjects.begin() + index);
    saveSubjects(dataDir_, subjects);
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "管理员删除课程", courseId);
    return true;
}


//14.15.16日志管理：查询，导出，清空
std::vector<std::string> AdminService::queryLogs(const User& admin,
                                                 const std::string& account,
                                                 const std::string& keyword) const {
    requireAdmin(admin);
    return LogManager::instance().query(account, keyword);
}

bool AdminService::exportLogs(const User& admin, const std::string& path) const {
    requireAdmin(admin);

    const bool ok = LogManager::instance().exportTo(path);
    if (ok) {
        LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                      "导出操作日志", path);
    }
    return ok;
}

bool AdminService::clearLogs(const User& admin) {
    requireAdmin(admin);

    LogManager::instance().clear();
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "清空操作日志");
    return true;
}


//17.18数据备份
bool AdminService::backupAll(const User& admin) {
    requireAdmin(admin);

    int backedUp = 0;
    for (const auto& file : kDataFiles) {
        if (FileManager::backup(dataDir_ + "/" + file,
                                backupDir_ + "/" + file + ".bak")) {
            ++backedUp;
        }
    }

    if (backedUp > 0) {
        LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                      "备份数据",
                                      std::to_string(backedUp) + " 个文件");
    }
    return backedUp > 0;
}
//恢复
bool AdminService::restoreAll(const User& admin) {
    requireAdmin(admin);

    int restored = 0;
    for (const auto& file : kDataFiles) {
        if (FileManager::restore(backupDir_ + "/" + file + ".bak",
                                 dataDir_ + "/" + file)) {
            ++restored;
        }
    }

    if (restored == 0) {
        return false;
    }

    //先记日志，再重新加载；加载成功后 admin 引用失效，调用方必须立即返回
    LogManager::instance().record(admin.getAccount(), admin.roleName(),
                                  "恢复数据",
                                  std::to_string(restored) + " 个文件");
    users_.load();
    return true;
}

} // namespace sms
