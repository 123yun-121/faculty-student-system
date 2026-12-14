#pragma once

#include <string>
#include <vector>

namespace sms {

class User;
class UserManager;

// 管理员业务：账号管理、学生/教师资料、成绩/班级/科目、日志、备份恢复
class AdminService {
public:
    explicit AdminService(UserManager& users,
                          std::string dataDir = "data",
                          std::string backupDir = "backup");

    // ---------- 账号 ----------
    std::vector<std::string> listUsers(const User& admin) const;

    bool addStudent(const User& admin,
                    const std::string& studentId,
                    const std::string& rawPassword,
                    const std::string& name,
                    const std::string& gender,
                    const std::string& grade,
                    const std::string& phone);

    bool addTeacher(const User& admin,
                    const std::string& teacherId,
                    const std::string& rawPassword,
                    const std::string& name,
                    const std::string& phone);

    bool addAdmin(const User& admin,
                  const std::string& account,
                  const std::string& rawPassword);

    bool deleteUser(const User& admin, const std::string& account);
    bool setEnabled(const User& admin, const std::string& account, bool enabled);
    bool resetPassword(const User& admin, const std::string& account,
                       const std::string& newRawPassword);
    bool resetAllPasswords(const User& admin,
                           const std::string& defaultRawPassword);

    // 批量操作：文件一行一条，具体字段见各方法注释
    std::string batchAddStudents(const User& admin, const std::string& path);
    std::string batchAddTeachers(const User& admin, const std::string& path);
    std::string batchSetEnabled(const User& admin, const std::string& path,
                                bool enabled);
    std::string batchDeleteUsers(const User& admin, const std::string& path);

    // ---------- 学生 / 教师资料 ----------
    std::vector<std::string> listStudents(const User& admin) const;
    std::vector<std::string> listTeachers(const User& admin) const;

    bool updateStudent(const User& admin, const std::string& studentId,
                       const std::string& name, const std::string& gender,
                       const std::string& grade, const std::string& phone);
    bool deleteStudent(const User& admin, const std::string& studentId);

    bool updateTeacher(const User& admin, const std::string& teacherId,
                       const std::string& name, const std::string& phone);
    bool deleteTeacher(const User& admin, const std::string& teacherId);

    // ---------- 成绩 ----------
    std::vector<std::string> listScores(const User& admin,
                                        const std::string& studentId = "",
                                        const std::string& courseId = "") const;
    bool setScore(const User& admin, const std::string& studentId,
                  const std::string& courseId, double value);
    bool deleteScore(const User& admin, const std::string& studentId,
                     const std::string& courseId);

    // ---------- 班级 ----------
    std::vector<std::string> listClasses(const User& admin) const;
    bool addClass(const User& admin, const std::string& className,
                  const std::string& teacherId);
    bool deleteClass(const User& admin, const std::string& className);
    bool setClassTeacher(const User& admin, const std::string& className,
                         const std::string& teacherId);
    bool addStudentToClass(const User& admin, const std::string& className,
                           const std::string& studentId);
    bool removeStudentFromClass(const User& admin, const std::string& className,
                                const std::string& studentId);

    // ---------- 科目 ----------
    std::vector<std::string> listSubjects(const User& admin) const;
    bool addSubject(const User& admin, const std::string& courseId,
                    const std::string& name);
    bool renameSubject(const User& admin, const std::string& courseId,
                       const std::string& newName);
    bool deleteSubject(const User& admin, const std::string& courseId);

    // ---------- 日志 / 备份 ----------
    std::vector<std::string> queryLogs(const User& admin,
                                       const std::string& account = "",
                                       const std::string& keyword = "") const;
    bool exportLogs(const User& admin, const std::string& path) const;
    bool clearLogs(const User& admin);

    bool backupAll(const User& admin);
    bool restoreAll(const User& admin);

private:
    void requireAdmin(const User& admin) const;

    UserManager& users_;
    std::string dataDir_;
    std::string backupDir_;
};

} // namespace sms
