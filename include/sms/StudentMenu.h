#pragma once

namespace sms {

class StudentService;
class User;

// 学生控制台菜单：个人信息、成绩、排名、导出、改密码、登录记录
// 与 runAdminMenu 对称，由 main 在学生登录成功后调用
void runStudentMenu(StudentService& service, User& student);

} // namespace sms
