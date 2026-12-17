# 示例数据

首次运行前执行 `scripts\init_data.bat`，会把本目录的 `*.txt` 复制到 `data\`。
运行时的 `data\*.txt` 已被 `.gitignore` 忽略，不会弄脏工作区。

约定：

- UTF-8 无 BOM，一行一条记录；
- 字段分隔符 `|`；
- 空字段写 `-`；
- 学生、教师的 **account 与学号/工号相同**：`S001`、`T001`。

## users.txt

格式：`account|pwdHash|roleInt|enabled`

```
admin|eea96ab5ea65bb0c|3|1      # 密码 admin123，超级管理员
T001|3443f831008aa56b|2|1       # 密码 teacher123，教师
S001|2987581e1e787950|1|1       # 密码 student123，学生
S002|2987581e1e787950|1|1       # 密码 student123，学生
```

哈希由 `Security::hash`（FNV-1a 64 位）生成。

## students.txt

格式：`studentId|name|gender|grade|phone`

```
S001|李小明|男|2024|13800000001
S002|王小红|女|2024|13800000002
```

班级不在这里存，统一由 `classes.txt` 维护。

## teachers.txt

格式：`teacherId|name|phone`

```
T001|王老师|13900000001
```

所辖班级由 `classes.txt` 的 `teacherId` 决定。

## classes.txt

格式：`className|teacherId|studentId1,studentId2,...`

```
计算机2501|T001|S001,S002
```

## subjects.txt

格式：`courseId|name`

```
CS101|C++程序设计
MA101|高等数学
```

## scores.txt

格式：`studentId|courseId|value`

```
S001|CS101|88.5
S001|MA101|91
S002|CS101|76
```

成绩用课程号关联；课程改名不影响成绩，删除课程前会检查是否还有成绩引用。

## 演示用批量导入文件

执行 `scripts\init_data.bat` 后，以下文件也会被复制到 `data\` 下：

- `batch_students.txt`：管理员端“批量导入学生”，默认路径 `data/batch_students.txt`，
  格式 `studentId|password|name|gender|grade|phone`；示例新增 S003～S005，初始密码 `123456`。
- `batch_teachers.txt`：管理员端“批量导入教师”，默认路径 `data/batch_teachers.txt`，
  格式 `teacherId|password|name|phone`；示例新增 T002、T003，初始密码 `123456`。
- `batch_accounts.txt`：管理员端批量启用/禁用/删除账号的演示名单，一行一个账号。
- `import_scores.txt`：教师端“批量导入成绩”的正常数据，路径填 `data/import_scores.txt`，
  格式 `学号|课程号|分数`，示例给 T001 班上的 S001、S002 录入 CS101、MA101 成绩。
- `import_scores_errors.txt`：教师端批量导入的错误演示文件，包含越界、课程号不存在、
  非本班学生、格式错误等情况；路径填 `data/import_scores_errors.txt`。

