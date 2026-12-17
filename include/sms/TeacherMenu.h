#pragma once

#include "sms/Teacher.h"
#include "sms/TeacherService.h"

namespace sms {

// 教师端控制台菜单：只负责界面交互，业务逻辑交给 TeacherService
// teacher 使用非 const 引用，因为“修改密码”需要更新内存中的教师对象
void runTeacherMenu(TeacherService& service, Teacher& teacher);

} // namespace sms