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
计算机2401|T001|S001,S002
```

## subjects.txt

一行一个科目名：

```
C++程序设计
高等数学
```

## scores.txt

格式：`studentId|subject|value`

```
S001|C++程序设计|88.5
S001|高等数学|91
S002|C++程序设计|76
```

科目名要和 `subjects.txt` 保持一致。
