# 师生管理系统（faculty-student-system）

面向对象程序设计（C++）课程实践项目。控制台程序，数据保存在本地文本文件中，不使用数据库。

## 模块分工

| 模块 | 负责内容 | 对应需求 |
|---|---|---|
| 教师端 + 文件读写 | 教师端主体、批量导入导出 | （二）1—6、（四）1 |
| 学生端 | 只读查询、排名、导出 | （一）1—5 |
| 管理员端 + 权限地基 + 收尾 | 账号管理、权限、日志、备份 | （三）1—3、（四）3、（五）1—2 |

详细分工与接口约定见 [docs/02-分工与接口约定.md](docs/02-分工与接口约定.md)。

## 环境要求

- C++17
- g++ ≥ 9 或 MSVC 2022
- CMake ≥ 3.16（可选，也可直接用 g++）

## 构建与运行

Windows 下双击 `scripts\build.bat`，或命令行：

```bat
scripts\build.bat
bin\sms.exe
```

也可以使用 CMake：

```bash
cmake -S . -B build
cmake --build build
./bin/sms.exe
```

首次运行前初始化演示数据：

```bat
scripts\init_data.bat
```

## 目录结构

```
faculty-student-system/
├─ README.md
├─ CMakeLists.txt
├─ docs/                       # 需求、分工、接口、开发日志
│  ├─ 01-需求说明书.md
│  ├─ 02-分工与接口约定.md
│  ├─ 03-开发日志.md
│  └─ 04-Git协作入门.md
├─ include/sms/                # 公共头文件（队友只 include 这里）
│  ├─ common.h                 # Role、SmsException、requireRole
│  ├─ Security.h / Session.h
│  ├─ Score.h / ClassInfo.h / Subject.h
│  ├─ User.h / Student.h / Teacher.h / Admin.h
│  ├─ UserManager.h / LogManager.h / FileManager.h
│  ├─ StudentRecord.h / TeacherRecord.h
│  └─ AdminService.h / AdminMenu.h
├─ src/
│  ├─ core/                    # 实体与工具：Account/Security/Score/User/...
│  ├─ service/                 # 业务层：UserManager/StudentService/...
│  ├─ ui/                      # 登录页、各角色菜单
│  └─ main.cpp
├─ data/
│  └─ sample/                  # 初始化模板；运行时 data/*.txt 不入库
├─ logs/                       # operation.log
├─ export/                     # 导出的报表
├─ backup/                     # 数据备份
├─ scripts/                    # init_data.bat、build.bat
├─ tests/                      # 最小测试
└─ bin/                        # 构建产物，不入库
```

## 分支约定

- `main`：可编译、可运行的稳定版本；
- `dev-student`：学生端；
- `dev-teacher`：教师端；
- `dev-admin`：管理员端/权限地基。

功能开发在自己的分支进行，合并前至少一人 review。

## 数据与日志

- 数据文件：`data/users.txt`、`data/students.txt`、`data/teachers.txt`、`data/scores.txt`、`data/classes.txt`、`data/subjects.txt`；
- 字段分隔符：`|`，一行一条记录；
- 日志文件：`logs/operation.log`，格式 `时间|账号|角色|操作|详情`；
- 密码统一经 `Security::hash` 存储，不保存明文。

具体字段与接口见 [docs/02-分工与接口约定.md](docs/02-分工与接口约定.md)。
