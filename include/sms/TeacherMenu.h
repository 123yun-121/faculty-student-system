#pragma once

#include "sms/Teacher.h"
#include "sms/TeacherService.h"

namespace sms {

// 教师端控制台菜单：只负责界面交互，业务逻辑交给 TeacherService
void runTeacherMenu(TeacherService& service, const Teacher& teacher);

} // namespace sms