# 示例数据

首次运行前执行 `scripts\init_data.bat`，会把本目录的 `*.txt` 复制到 `data\`。
运行时的 `data\*.txt` 已被 `.gitignore` 忽略，不会弄脏工作区。

## users.txt

格式：`account|pwdHash|roleInt|enabled`

```
admin|eea96ab5ea65bb0c|3|1      # 密码 admin123，超级管理员
T001|3443f831008aa56b|2|1       # 密码 teacher123，教师
S001|2987581e1e787950|1|1       # 密码 student123，学生
```

哈希由 `Security::hash`（FNV-1a 64 位）生成；如果实现换了算法，需要重新生成示例数据。

## 其他数据文件

`students.txt`、`scores.txt`、`classes.txt`、`subjects.txt` 的字段尚未最终定稿，
定稿后在本目录补充示例文件，并在 `docs/02-分工与接口约定.md` 中同步格式。
