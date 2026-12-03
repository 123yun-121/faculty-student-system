# Git 协作入门（给第一次用 GitHub 的组员）

> 目标：不改 `main`、不丢代码、每个人在自己的分支上开发，通过 Pull Request 合并。
> 按下面的顺序做一遍即可；遇到问题先在群里问，不要自己 force push。

## 0. 准备工具

| 工具 | 用途 | 说明 |
|---|---|---|
| GitHub 账号 | 访问仓库、开 PR | 没有就先用邮箱注册 |
| GitHub Desktop | 图形化 Git（推荐） | https://desktop.github.com |
| C++ 编译器 | 编译项目 | MSYS2/MinGW-w64，或 Visual Studio 2022 |
| 编辑器 | 写代码 | VS Code / Dev-C++ / CLion 均可 |

命令行版 Git 也可以用，但第一次建议先用 GitHub Desktop，少踩坑。

## 1. 加入仓库

1. 把你的 **GitHub 用户名** 发给管理员端负责人；
2. 对方在仓库 `Settings → Collaborators → Add people` 里邀请你；
3. 到 GitHub 通知或邮箱里点 **Accept invitation**；
4. 只有接受邀请后你才有 push 权限。公开仓库不邀请也能看，但不能推代码。

仓库地址：

```
https://github.com/123yun-121/faculty-student-system
```

## 2. 克隆到本地

### 用 GitHub Desktop（推荐）

1. 安装并打开 GitHub Desktop，用 GitHub 账号登录；
2. 菜单 `File → Clone repository`；
3. 选 `URL`，粘贴上面的仓库地址；
4. 本地路径选一个 **不含中文和空格** 的目录，例如 `D:\cpp\faculty-student-system`；
5. 点 `Clone`。

### 用命令行

```bash
git clone https://github.com/123yun-121/faculty-student-system.git
cd faculty-student-system
```

第一次 push 如果需要登录，GitHub 不再接受账号密码：
- 用 GitHub Desktop 会自动浏览器登录；
- 命令行用 Git Credential Manager 弹出的浏览器登录，或使用 Personal Access Token。

## 3. 建自己的分支

**不要直接在 `main` 上改代码。** 每人一个长期分支：

| 模块 | 分支名 |
|---|---|
| 学生端 | `dev-student` |
| 教师端 | `dev-teacher` |
| 管理员端/地基 | `dev-admin` |

GitHub Desktop：`Branch → New branch`，输入分支名，基于 `main` 创建。
命令行：

```bash
git checkout -b dev-student
```

## 4. 每天的标准流程

### 开始写代码前

1. 切回 `main`，点 `Pull origin` 拉最新；
2. 切回自己的分支；
3. `Branch → Merge into current branch`，选 `main`，把最新代码合进来；
4. 如果有冲突，先停下来在群里问，不要乱删别人的代码。

命令行等价：

```bash
git checkout main
git pull origin main
git checkout dev-student
git merge main
```

### 写完代码后

1. GitHub Desktop 左侧会列出改动；
2. 在左下角写 Summary，例如 `feat: 实现学生成绩查询`；
3. 点 `Commit to dev-student`；
4. 点 `Push origin`；
5. 第一次 push 后，GitHub 会提示 `Compare & pull request`，点进去：
   - base 选 `main`，compare 选你的分支；
   - 写清楚改了什么；
   - 点 `Create pull request`；
6. 找另一位组员 review，确认后 merge；
7. merge 后切回 `main`，`Pull origin`，再开下一轮。

命令行等价：

```bash
git add .
git commit -m "feat: 实现学生成绩查询"
git push -u origin dev-student
```

## 5. 你负责哪些文件

先读 [02-分工与接口约定](02-分工与接口约定.md)，接口以那份文档为准。

| 模块 | 建议新增/修改的文件 | 对应需求 |
|---|---|---|
| 学生端 | `include/sms/StudentService.h`、`src/service/StudentService.cpp`、`src/ui/StudentMenu.cpp` | （一）1—5 |
| 教师端 | `include/sms/TeacherService.h`、`src/service/TeacherService.cpp`、`include/sms/ImportService.h`、`src/service/ImportService.cpp`、`src/ui/TeacherMenu.cpp` | （二）1—6、（四）1 |
| 管理员端/地基 | `src/core/*.cpp`（Security/FileManager/LogManager/User/UserManager/Session/Score）、`src/service/AdminService.cpp`、`src/ui/LoginUI.cpp`、`src/main.cpp` | （三）1—3、（四）3、（五）1—2 |

约定：

- 所有类放在 `namespace sms`；
- 公共头文件 `include/sms/User.h`、`Score.h`、`FileManager.h` 等已经定好，**先不要改**；确实需要改，先在群里说；
- 文件读写统一走 `FileManager`，日志统一走 `LogManager`，密码统一走 `Security::hash`；
- 异常统一抛 `SmsException`；
- 不要在 Service 里直接 `fstream` 开文件。

## 6. 开发顺序（很重要）

公共类目前只有头文件，`.cpp` 实现还没写。建议顺序：

1. **管理员端先做地基**：`Security`、`FileManager`、`LogManager`、`User/Student/Teacher/Admin`、`UserManager`、`Session`、`Score`，推上 `main`；
2. 学生端/教师端先按 `docs/02` 写自己的 Service 头文件和空实现，不要等；
3. 地基实现合入后，再 `Pull origin`，联调登录和各自菜单；
4. 最后接 `AdminService`、日志、备份和批量导入导出。

在地基没完成前，`scripts\build.bat` 可能出现 `undefined reference`，这是正常的，不是你的代码写错了。
可以先只做语法检查：

```bash
g++ -std=c++17 -Iinclude -fsyntax-only src/service/StudentService.cpp
```

## 7. 编译环境

### 方案 A：MSYS2 / MinGW-w64（推荐，和现有脚本一致）

1. 安装 MSYS2：https://www.msys2.org
2. 打开 MSYS2 UCRT64 终端，执行：

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc
```

3. 把 `C:\msys64\ucrt64\bin` 加入系统 PATH；
4. 重新打开终端，执行 `g++ --version` 确认；
5. 在项目根目录运行：

```bat
scripts\build.bat
bin\sms.exe
```

### 方案 B：Visual Studio 2022

1. 安装 Visual Studio 2022 Community，勾选“使用 C++ 的桌面开发”；
2. 用 VS 打开项目根目录（支持 CMake）；
3. 选择 `CMakeLists.txt` 构建即可。

如果 `scripts\build.bat` 提示找不到 g++，优先检查 PATH；不要改别人的编译脚本。

## 8. 不要提交的东西

`.gitignore` 已经忽略：

- `bin/`、`build/`、`*.exe`；
- `data/*.txt`（示例数据在 `data/sample/`，运行数据不入库）；
- `logs/`、`export/`、`backup/`。

不要用 `git add -f` 强行提交这些文件。提交前在 GitHub Desktop 里看一眼文件列表，确认没有 exe、日志、个人数据。

## 9. 协作规矩

- 不直接 push `main`；
- 不 `git push --force`，尤其不要对 `main`；
- 不改别人的分支；
- 一次 PR 只做一件事，标题写清楚；
- 合并前至少一位组员看过；
- 遇到冲突、登录失败、编译报错，先在群里说，不要反复试 force push；
- 代码文件统一 UTF-8 编码，避免中文注释乱码。

## 10. 第一次任务清单

- [ ] 注册 GitHub 账号，把用户名发给管理员端负责人
- [ ] 接受 Collaborator 邀请
- [ ] 安装 GitHub Desktop，克隆仓库
- [ ] 建自己的分支 `dev-student` / `dev-teacher`
- [ ] 读 `docs/02-分工与接口约定.md`
- [ ] 建自己的 Service 头文件和空实现，先让 `-fsyntax-only` 通过
- [ ] commit + push，开第一个 Pull Request
- [ ] 在群里说一声“第一个 PR 已提”

## 11. 常见问题

**Q：push 时让我输入用户名密码？**
A：GitHub 不接受账号密码。用 GitHub Desktop 登录；命令行用浏览器登录或 Personal Access Token。

**Q：`g++` 不是内部或外部命令？**
A：编译器没装或没进 PATH。按第 7 节装 MSYS2，或改用 Visual Studio。

**Q：编译报 `undefined reference to ...`？**
A：对应的 `.cpp` 还没实现，或没被编译进去。先确认地基 `.cpp` 已经合入；不要自己复制一份别人的实现。

**Q：中文输出乱码？**
A：源文件保存为 UTF-8；Git Bash 可执行 `chcp 65001`；Windows 控制台字体也可能影响显示。

**Q：Pull 的时候冲突了？**
A：停下来，把冲突文件和提示发到群里。不要直接删别人的代码，也不要用 force push 覆盖。

**Q：我不小心在 main 上改了怎么办？**
A：不要 push。把改动复制到自己的分支，或 `git stash` 后切分支再 `git stash pop`；不确定就群里问。
