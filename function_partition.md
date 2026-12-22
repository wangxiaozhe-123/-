# 《班级考勤管理系统》功能模块与函数级划分（讨论稿 v0.2）

> 项目目录：`D:\IOT-pro`  
> 技术约束：纯 C99、控制台版本、本地 CSV/TXT 文件存储、无数据库、无网络、无第三方库、无辅助设备  
> 文件命名：文件名、目录名、函数名统一使用英文  
> 依据文档：`system_analysis.md`  
> 物理文件：`attendance_system.h` + `attendance_system.c`（一个 `.c` 对应一个 `.h`）  
> 登录方式：管理员登录需输入口令，首次默认 `admin123`，可在菜单中修改并保存到本地文件；普通学生使用学号登录。  
> 说明：`.h` 用于枚举、宏、函数声明；`.c` 用于函数实现。物理上只保留一个 `.c` 和一个 `.h`，逻辑上仍按 9 个模块分区，函数名保留模块前缀。每个函数均给出 **函数名、参数、返回值、功能**。

---

## 1. 划分原则

1. **单一职责**：一个模块只负责一类业务，例如学生管理、考勤管理、统计预警分开。
2. **界面与业务分离**：`ui` 逻辑只负责菜单显示和调用，不直接操作数据结构细节。
3. **数据与逻辑分离**：`storage` 逻辑负责文件读写，业务模块负责内存数据操作。
4. **纯 C 实现**：全部使用 C 标准库，函数接口不依赖 C++、数据库或第三方库。
5. **英文命名**：文件名、目录名、函数名统一使用英文，避免 C99 对中文命名支持不佳。
6. **单文件模块化**：物理上只有一个 `.c` 和一个对应 `.h`；逻辑模块通过代码分区和函数前缀体现。
7. **统一返回值约定**：除特别说明外，`int` 返回值 `1` 表示成功，`0` 表示失败或未找到；指针返回 `NULL` 表示未找到或失败；计数类返回 `>=0` 的整数。

---

## 2. 总体模块划分

| 模块编号 | 模块名称 | 逻辑模块 / 物理位置 | 主要职责 | 依赖模块 |
|---|---|---|---|---|
| M01 | 数据结构与类型定义 | `attendance_system.h` 中的 types 区 | 定义结构体、枚举、宏 | 无 |
| M02 | 通用工具模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 utils 分区 | 安全输入、字符串处理、日期/课次校验、CSV 解析、确认提示 | M01 |
| M03 | 学生管理模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 student 分区 | 学生信息增删改查、按学号排序、显示 | M01、M02 |
| M04 | 考勤管理模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 attendance 分区 | 考勤记录增删改查、批量登记、记录显示 | M01、M02 |
| M05 | 统计预警模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 stats 分区 | 个人统计、班级统计、旷课超标预警 | M01、M02 |
| M06 | 文件存储模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 storage 分区 | CSV 读写、TXT 备份与恢复 | M01、M02、M03、M04 |
| M07 | 身份识别模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 auth 分区 | 身份选择、管理员口令校验与修改、学生学号识别 | M01、M02、M03、M06 |
| M08 | 控制台界面模块 | `attendance_system.h` 声明 + `attendance_system.c` 的 ui 分区 | 菜单显示、用户交互、功能分发 | M02～M07 |
| M09 | 主控模块 | `attendance_system.c` 的 main 分区 | 程序入口、初始化、主循环、资源释放 | M06、M08 |

逻辑依赖关系示意：

```text
attendance_system.c
 ├── utils section
 ├── student section      ──> utils
 ├── attendance section   ──> utils
 ├── stats section        ──> utils
 ├── storage section      ──> student / attendance / utils
 ├── auth section         ──> storage / student / utils
 ├── ui section           ──> auth / student / attendance / stats / storage / utils
 └── main section         ──> storage / ui
```

---

## 3. 核心数据结构定义

> 第一版已确认采用 **动态数组** 实现学生列表和考勤列表，便于遍历、排序和文件存取。

```c
/* attendance_system.h —— 唯一头文件：枚举、宏、函数声明 */

#define MAX_ID_LEN              20
#define MAX_NAME_LEN            30
#define MAX_DATE_LEN            11      /* YYYY-MM-DD + '\0' */
#define MAX_SESSION_LEN         20      /* 例如：第1-2节 */
#define WARN_THRESHOLD          3       /* 旷课次数 > 3 触发预警 */
#define LEAVE_TRUANT_THRESHOLD  3       /* 请假次数 >= 3 计入旷课 */
#define MAX_PASSWORD_LEN        32
#define DEFAULT_ADMIN_PASSWORD  "admin123"          /* 首次启动默认口令 */
#define FILE_ADMIN_PASSWORD     "admin_password.txt" /* 管理员口令存储文件 */

#define FILE_STUDENTS         "students.csv"
#define FILE_ATTENDANCE       "attendance.csv"
#define FILE_STUDENTS_BAK     "students_backup.txt"
#define FILE_ATTENDANCE_BAK   "attendance_backup.txt"

/* 考勤状态 */
typedef enum {
    ST_PRESENT = 1,   /* 出勤 */
    ST_LATE,          /* 迟到，计入旷课 */
    ST_ABSENT,        /* 缺勤，计入旷课 */
    ST_LEAVE          /* 请假，达到阈值后计入旷课 */
} AttendanceStatus;

/* 用户角色 */
typedef enum {
    ROLE_ADMIN = 1,   /* 管理员 */
    ROLE_STUDENT = 2  /* 普通学生 */
} UserRole;

/* 学生信息 */
typedef struct {
    char id[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
} Student;

/* 考勤记录 */
typedef struct {
    char date[MAX_DATE_LEN];
    char session[MAX_SESSION_LEN];   /* 格式：第X-Y节 */
    char studentId[MAX_ID_LEN];
    AttendanceStatus status;
} AttendanceRecord;

/* 学生动态数组 */
typedef struct {
    Student *items;
    int count;
    int capacity;
} StudentList;

/* 考勤记录动态数组 */
typedef struct {
    AttendanceRecord *items;
    int count;
    int capacity;
} AttendanceList;

/* 当前会话 */
typedef struct {
    UserRole role;
    char studentId[MAX_ID_LEN];
    int loggedIn;
} Session;

/* 个人出勤统计结果 */
typedef struct {
    int total;
    int present;
    int late;
    int absent;
    int leave;
    int truant;      /* 旷课次数 */
    double rate;     /* 出勤率 */
} StudentStat;

/* 班级出勤统计结果 */
typedef struct {
    int totalRecords;
    int present;
    int late;
    int absent;
    int leave;
    int truant;      /* 旷课次数合计 */
    double rate;     /* 出勤率 */
} ClassStat;

/* 预警条目 */
typedef struct {
    char studentId[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    int truantCount; /* 旷课次数 */
} WarningItem;
```

---

## 4. 函数级定义

---

## 4.1 M02 通用工具模块（utils）

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `int utils_readIntInRange(const char *prompt, int min, int max)` | `prompt`：提示语；`min`：最小值；`max`：最大值 | 合法整数 | 循环读取整数，输入非整数或越界时提示重新输入 |
| `void utils_readString(const char *prompt, char *buf, int bufSize)` | `prompt`：提示语；`buf`：输出缓冲区；`bufSize`：缓冲区大小 | 无 | 读取一行字符串，去掉末尾换行符，超长时截断并保证结尾有 `'\0'` |
| `int utils_readNonEmptyString(const char *prompt, char *buf, int bufSize)` | `prompt`：提示语；`buf`：输出缓冲区；`bufSize`：缓冲区大小 | `1` 成功；`0` 输入为空 | 读取非空字符串，空输入时提示重新输入或直接返回失败 |
| `int utils_validateDate(const char *date)` | `date`：待校验日期字符串 | `1` 合法；`0` 非法 | 校验日期是否符合 `YYYY-MM-DD` 形式，并做简单的月份、天数范围检查 |
| `int utils_validateSession(const char *session)` | `session`：待校验课次字符串 | `1` 合法；`0` 非法 | 校验课次是否符合“第X-Y节”格式，X、Y 为 1～12 且 X < Y |
| `int utils_validateStatusChoice(int choice, AttendanceStatus *outStatus)` | `choice`：用户输入的状态编号；`outStatus`：输出状态 | `1` 合法；`0` 非法 | 将 `1/2/3/4` 转换为出勤/迟到/缺勤/请假 |
| `const char *utils_statusToString(AttendanceStatus status)` | `status`：考勤状态枚举 | 状态字符串 | 将枚举转换为中文字符串，便于显示和写入文件 |
| `AttendanceStatus utils_stringToStatus(const char *s, int *ok)` | `s`：状态字符串；`ok`：转换是否成功的标志 | 考勤状态枚举 | 从 CSV/TXT 中读取状态字符串并转换为枚举 |
| `int utils_splitCsv(char *line, char *fields[], int fieldSize, int maxFields)` | `line`：可修改的 CSV 行；`fields`：字段指针数组；`fieldSize`：每个字段容量；`maxFields`：最多字段数 | 字段个数 | 使用英文逗号拆分 CSV 行，返回解析出的字段数量 |
| `char *utils_trim(char *s)` | `s`：待处理字符串 | 处理后字符串首地址 | 去掉字符串首尾空白字符 |
| `int utils_confirm(const char *message)` | `message`：确认提示语 | `1` 确认；`0` 取消 | 显示确认信息，读取 `y/n` 或 `1/2`，用于删除、修改等敏感操作 |
| `void utils_pause(void)` | 无 | 无 | 暂停程序，等待用户按回车后继续 |
| `void utils_clearScreen(void)` | 无 | 无 | 清屏；若考虑可移植性，可留空或用简单分隔线替代 |

---

## 4.2 M03 学生管理模块（student）

### 4.2.1 对外函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void student_initList(StudentList *list)` | `list`：学生列表指针 | 无 | 初始化学生动态数组，设置 `count=0`、`capacity=0`、`items=NULL` |
| `void student_freeList(StudentList *list)` | `list`：学生列表指针 | 无 | 释放学生列表占用的动态内存，并重置状态 |
| `int student_exists(const StudentList *list, const char *id)` | `list`：学生列表；`id`：学号 | `1` 存在；`0` 不存在 | 判断指定学号是否已存在 |
| `Student *student_findById(StudentList *list, const char *id)` | `list`：学生列表；`id`：学号 | 学生指针；未找到返回 `NULL` | 按学号精确查找学生 |
| `int student_findByName(const StudentList *list, const char *name, StudentList *outList)` | `list`：原列表；`name`：姓名关键字；`outList`：结果列表 | 匹配人数 | 按姓名关键字查找，结果写入 `outList`。该列表由调用方初始化和释放 |
| `int student_add(StudentList *list, const char *id, const char *name)` | `list`：学生列表；`id`：学号；`name`：姓名 | `1` 成功；`0` 失败 | 添加学生；学号重复或内存分配失败时返回 `0` |
| `int student_modifyName(StudentList *list, const char *id, const char *newName)` | `list`：学生列表；`id`：学号；`newName`：新姓名 | `1` 成功；`0` 未找到 | 根据学号修改学生姓名 |
| `int student_deleteById(StudentList *list, const char *id)` | `list`：学生列表；`id`：学号 | `1` 成功；`0` 未找到 | 根据学号删除学生；删除后数组元素前移 |
| `void student_printOne(const Student *student)` | `student`：学生指针 | 无 | 显示单个学生信息 |
| `void student_printAll(const StudentList *list)` | `list`：学生列表 | 无 | 显示所有学生信息及学生总数 |
| `void student_sortById(StudentList *list)` | `list`：学生列表 | 无 | 按学号升序排序 |

> 已确认：不需要按姓名升序排序，因此不提供 `student_sortByName` 函数。

### 4.2.2 内部函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `static int student_ensureCapacity(StudentList *list, int minCapacity)` | `list`：学生列表；`minCapacity`：最小容量 | `1` 成功；`0` 失败 | 检查并扩容学生数组，通常使用 `realloc` |

---

## 4.3 M04 考勤管理模块（attendance）

### 4.3.1 对外函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void attendance_initList(AttendanceList *list)` | `list`：考勤列表指针 | 无 | 初始化考勤动态数组 |
| `void attendance_freeList(AttendanceList *list)` | `list`：考勤列表指针 | 无 | 释放考勤列表内存 |
| `AttendanceRecord *attendance_findExact(AttendanceList *list, const char *date, const char *session, const char *studentId)` | `list`：考勤列表；`date`：日期；`session`：课次；`studentId`：学号 | 记录指针；未找到返回 `NULL` | 按“日期 + 课次 + 学号”精确查找一条考勤记录 |
| `int attendance_addRecord(AttendanceList *list, const char *date, const char *session, const char *studentId, AttendanceStatus status)` | `list`：考勤列表；`date`：日期；`session`：课次；`studentId`：学号；`status`：状态 | `1` 成功；`0` 失败 | 添加考勤记录；若同一学生同一日期同一课次已存在，则拒绝添加 |
| `int attendance_modifyStatus(AttendanceList *list, const char *date, const char *session, const char *studentId, AttendanceStatus newStatus)` | `list`：考勤列表；`date`：日期；`session`：课次；`studentId`：学号；`newStatus`：新状态 | `1` 成功；`0` 未找到 | 修改指定考勤记录的状态 |
| `int attendance_deleteRecord(AttendanceList *list, const char *date, const char *session, const char *studentId)` | `list`：考勤列表；`date`：日期；`session`：课次；`studentId`：学号 | `1` 成功；`0` 未找到 | 删除指定考勤记录 |
| `int attendance_deleteByStudent(AttendanceList *list, const char *studentId)` | `list`：考勤列表；`studentId`：学号 | 删除记录数 | 删除某名学生全部考勤记录，用于删除学生时的级联处理 |
| `int attendance_queryByStudent(const AttendanceList *list, const char *studentId, AttendanceList *outList)` | `list`：原列表；`studentId`：学号；`outList`：结果列表 | 匹配记录数 | 查询某学生全部考勤记录，结果写入 `outList` |
| `int attendance_queryByDate(const AttendanceList *list, const char *date, AttendanceList *outList)` | `list`：原列表；`date`：日期；`outList`：结果列表 | 匹配记录数 | 查询某日期全部考勤记录 |
| `int attendance_queryByStatus(const AttendanceList *list, AttendanceStatus status, AttendanceList *outList)` | `list`：原列表；`status`：状态；`outList`：结果列表 | 匹配记录数 | 查询指定状态的全部考勤记录 |
| `void attendance_printOne(const AttendanceRecord *record, const StudentList *students)` | `record`：考勤记录；`students`：学生列表，用于显示姓名 | 无 | 显示单条考勤记录 |
| `void attendance_printRecords(const AttendanceList *list, const StudentList *students)` | `list`：考勤列表；`students`：学生列表 | 无 | 显示多条考勤记录及记录总数 |
| `int attendance_registerBatch(AttendanceList *list, const StudentList *students, const char *date, const char *session)` | `list`：考勤列表；`students`：学生列表；`date`：日期；`session`：课次 | 成功登记人数 | 校验课次格式后，按学生名单逐个提示管理员输入状态，并批量添加考勤记录 |

### 4.3.2 内部函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `static int attendance_ensureCapacity(AttendanceList *list, int minCapacity)` | `list`：考勤列表；`minCapacity`：最小容量 | `1` 成功；`0` 失败 | 检查并扩容考勤数组 |
| `static const char *attendance_findStudentName(const StudentList *students, const char *studentId)` | `students`：学生列表；`studentId`：学号 | 姓名字符串；未找到返回学号 | 显示考勤记录时辅助查询学生姓名 |

---

## 4.4 M05 统计预警模块（stats）

### 4.4.1 对外函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `int stats_calcStudent(const AttendanceList *list, const char *studentId, StudentStat *outStat)` | `list`：考勤列表；`studentId`：学号；`outStat`：统计结果 | `1` 有记录；`0` 无记录 | 统计某学生出勤、迟到、缺勤、请假次数、旷课次数和出勤率 |
| `void stats_printStudent(const Student *student, const StudentStat *stat)` | `student`：学生指针；`stat`：统计结果 | 无 | 显示个人出勤统计结果 |
| `int stats_calcClassByDate(const AttendanceList *list, const char *date, ClassStat *outStat)` | `list`：考勤列表；`date`：日期；`outStat`：统计结果 | `1` 有记录；`0` 无记录 | 统计指定日期班级整体出勤情况 |
| `int stats_calcClassAll(const AttendanceList *list, ClassStat *outStat)` | `list`：考勤列表；`outStat`：统计结果 | `1` 有记录；`0` 无记录 | 统计全部考勤记录的班级整体出勤情况 |
| `void stats_printClass(const ClassStat *stat, const char *title)` | `stat`：班级统计结果；`title`：标题 | 无 | 显示班级出勤统计结果 |
| `int stats_countTruantByStudent(const AttendanceList *list, const char *studentId)` | `list`：考勤列表；`studentId`：学号 | 旷课次数 | 按确认口径统计某学生旷课次数 |
| `int stats_getWarningList(const StudentList *students, const AttendanceList *list, WarningItem *outItems, int maxItems)` | `students`：学生列表；`list`：考勤列表；`outItems`：预警数组；`maxItems`：数组最大容量 | 预警学生人数 | 找出旷课次数大于 `WARN_THRESHOLD` 的学生，写入预警数组 |
| `void stats_printWarnings(const WarningItem *items, int count)` | `items`：预警数组；`count`：预警人数 | 无 | 显示旷课次数超标信息；无预警时提示“暂无旷课超标学生” |

### 4.4.2 内部函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `static int stats_computeTruant(int absent, int late, int leave)` | `absent`：缺勤次数；`late`：迟到次数；`leave`：请假次数 | 旷课次数 | 按确认口径计算旷课次数：缺勤 + 迟到 + 请假达到阈值后的次数 |

### 4.4.3 统计口径说明

```text
出勤率 = 出勤次数 / 有记录的总次数 × 100%

旷课次数 = 缺勤次数 + 迟到次数 + (请假次数 >= LEAVE_TRUANT_THRESHOLD ? 请假次数 : 0)

预警条件：旷课次数 > WARN_THRESHOLD（即旷课 4 次及以上）
```

- 迟到算旷课，不计入出勤率；
- 请假不计入出勤率；
- 请假次数达到 3 次及以上时，全部请假次数计入旷课；不足 3 次时不计入旷课；
- 预警阈值固定为 3，请假计入旷课阈值固定为 3，均不提供修改入口；
- 若某学生没有考勤记录，`stats_calcStudent` 返回 `0`，不计算出勤率。

> 说明：本版将“请假三次以上”按“请假 3 次及以上（含 3 次）”处理。若你希望严格大于 3 次，只需把 `LEAVE_TRUANT_THRESHOLD` 从 `3` 改为 `4`。

---

## 4.5 M06 文件存储模块（storage）

### 4.5.1 对外函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `int storage_fileExists(const char *path)` | `path`：文件路径 | `1` 存在；`0` 不存在 | 判断文件是否存在 |
| `int storage_loadAdminPassword(char *outPassword, int bufSize)` | `outPassword`：输出缓冲区；`bufSize`：缓冲区大小 | `1` 成功；`0` 失败 | 从 `admin_password.txt` 读取管理员口令；文件不存在时可返回失败，由 `auth_initAdminPassword` 写入默认口令 |
| `int storage_saveAdminPassword(const char *password)` | `password`：待保存口令 | `1` 成功；`0` 失败 | 将管理员口令写入 `admin_password.txt` |
| `int storage_loadStudents(const char *path, StudentList *list)` | `path`：学生数据文件路径；`list`：学生列表 | `1` 成功；`0` 失败 | 从 CSV/TXT 读取学生信息到内存；文件不存在时按空列表处理或返回失败，由主控决定 |
| `int storage_saveStudents(const char *path, const StudentList *list)` | `path`：保存路径；`list`：学生列表 | `1` 成功；`0` 失败 | 将学生信息保存为 CSV 格式 |
| `int storage_loadAttendance(const char *path, AttendanceList *list, const StudentList *students)` | `path`：考勤数据路径；`list`：考勤列表；`students`：学生列表，用于校验学号 | `1` 成功；`0` 失败 | 从 CSV/TXT 读取考勤记录；学生不存在的记录可跳过并提示 |
| `int storage_saveAttendance(const char *path, const AttendanceList *list)` | `path`：保存路径；`list`：考勤列表 | `1` 成功；`0` 失败 | 将考勤记录保存为 CSV 格式 |
| `int storage_backupStudents(const char *path, const StudentList *list)` | `path`：备份路径；`list`：学生列表 | `1` 成功；`0` 失败 | 将学生信息备份为 TXT 文件 |
| `int storage_backupAttendance(const char *path, const AttendanceList *list)` | `path`：备份路径；`list`：考勤列表 | `1` 成功；`0` 失败 | 将考勤记录备份为 TXT 文件 |
| `int storage_restoreStudentsFromTxt(const char *path, StudentList *list)` | `path`：备份路径；`list`：学生列表 | `1` 成功；`0` 失败 | 从 TXT 备份恢复学生信息 |
| `int storage_restoreAttendanceFromTxt(const char *path, AttendanceList *list, const StudentList *students)` | `path`：备份路径；`list`：考勤列表；`students`：学生列表 | `1` 成功；`0` 失败 | 从 TXT 备份恢复考勤记录 |
| `int storage_loadAll(StudentList *students, AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | `1` 成功；`0` 失败 | 使用默认路径一次性加载学生和考勤数据 |
| `int storage_saveAll(const StudentList *students, const AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | `1` 成功；`0` 失败 | 使用默认路径一次性保存学生和考勤数据 |
| `int storage_backupAll(const StudentList *students, const AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | `1` 成功；`0` 失败 | 一次性生成学生和考勤的 TXT 备份 |

### 4.5.2 文件格式约定

`students.csv`：

```csv
学号,姓名
20240101,张三
20240102,李四
```

`attendance.csv`：

```csv
日期,课次,学号,状态
2026-12-21,第1-2节,20240101,出勤
2026-12-21,第1-2节,20240102,迟到
2026-12-21,第3-4节,20240103,请假
```

`admin_password.txt`：

```text
admin123
```

> 第一版口令以明文保存，仅用于课程设计演示；如需真实安全方案，应进行加密或哈希处理。

说明：

- CSV 文件本质是纯文本，纯 C 标准库可直接读写；
- Excel 可直接打开 CSV 文件；
- 状态字段写入中文字符串，如“出勤”“迟到”“缺勤”“请假”；
- 课次字段统一采用“第1-2节”“第3-4节”等格式；
- 若出现中文乱码，可在文件开头写入 UTF-8 BOM，该处理可封装为内部函数 `static void storage_writeBom(FILE *fp)`；
- 姓名中应避免使用英文逗号，以免破坏 CSV 字段结构。

---

## 4.6 M07 身份识别模块（auth）

模块内部静态变量：

```c
static char g_adminPassword[MAX_PASSWORD_LEN];
```

> 启动时由 `auth_initAdminPassword` 从 `admin_password.txt` 读入；若文件不存在，则写入默认口令 `admin123`。

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void auth_initAdminPassword(void)` | 无 | 无 | 从本地文件加载管理员口令到 `g_adminPassword`；文件不存在时写入默认口令 |
| `int auth_selectRole(Session *session)` | `session`：当前会话指针 | `1` 成功；`0` 失败 | 提示用户选择身份：管理员或普通学生，并写入 `session->role`；选择管理员后调用 `auth_loginAdmin` |
| `int auth_verifyAdminPassword(const char *input)` | `input`：用户输入的口令字符串 | `1` 正确；`0` 错误 | 将输入口令与 `g_adminPassword` 比较，校验管理员身份 |
| `int auth_loginAdmin(void)` | 无 | `1` 成功；`0` 失败 | 提示管理员输入口令，调用 `auth_verifyAdminPassword` 完成校验 |
| `int auth_changeAdminPassword(void)` | 无 | `1` 成功；`0` 失败 | 验证原口令后，输入两次新口令；确认一致后保存到文件并更新 `g_adminPassword` |
| `int auth_identifyStudent(const StudentList *students, Session *session)` | `students`：学生列表；`session`：当前会话指针 | `1` 成功；`0` 学号不存在 | 普通学生输入学号，校验存在后写入 `session->studentId` |
| `int auth_isAdmin(const Session *session)` | `session`：当前会话指针 | `1` 管理员；`0` 非管理员 | 判断当前身份是否为管理员 |
| `void auth_printSession(const Session *session)` | `session`：当前会话指针 | 无 | 显示当前身份信息；普通学生显示学号，管理员显示“管理员” |

> 本模块做身份识别、管理员口令校验与修改、普通学生学号校验，不做复杂权限控制。普通学生登录后只能进入本人考勤查询菜单。

---

## 4.7 M08 控制台界面模块（ui）

### 4.7.1 菜单显示函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void ui_showTitle(const char *title)` | `title`：标题文本 | 无 | 显示统一标题栏 |
| `void ui_showIdentityMenu(void)` | 无 | 无 | 显示身份选择菜单 |
| `void ui_showAdminMenu(void)` | 无 | 无 | 显示管理员菜单 |
| `void ui_showStudentMenu(const Session *session)` | `session`：当前会话 | 无 | 显示普通学生菜单，并显示当前学号；菜单中不包含班级整体统计入口 |
| `void ui_showMessage(const char *msg)` | `msg`：提示信息 | 无 | 显示通用提示信息 |
| `void ui_showError(const char *msg)` | `msg`：错误信息 | 无 | 显示错误提示信息 |

### 4.7.2 管理员功能处理函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void ui_handleStudentManage(StudentList *students, AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | 无 | 学生信息管理入口，调用添加、修改、删除、查询、显示、排序等功能 |
| `void ui_handleAddStudent(StudentList *students)` | `students`：学生列表 | 无 | 输入学号和姓名，调用 `student_add` |
| `void ui_handleModifyStudent(StudentList *students)` | `students`：学生列表 | 无 | 输入学号和新的姓名，调用 `student_modifyName` |
| `void ui_handleDeleteStudent(StudentList *students, AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | 无 | 二次确认后删除学生，并调用 `attendance_deleteByStudent` 删除其考勤记录 |
| `void ui_handleQueryStudent(const StudentList *students)` | `students`：学生列表 | 无 | 按学号或姓名查询学生 |
| `void ui_handleSortStudents(StudentList *students)` | `students`：学生列表 | 无 | 按学号升序排序，不提供按姓名排序 |
| `void ui_handleAttendanceRegister(AttendanceList *attendance, const StudentList *students)` | `attendance`：考勤列表；`students`：学生列表 | 无 | 输入日期和课次，调用 `attendance_registerBatch` |
| `void ui_handleAttendanceModify(AttendanceList *attendance, const StudentList *students)` | `attendance`：考勤列表；`students`：学生列表 | 无 | 输入日期、课次、学号和新状态，调用 `attendance_modifyStatus` |
| `void ui_handleAttendanceDelete(AttendanceList *attendance, const StudentList *students)` | `attendance`：考勤列表；`students`：学生列表 | 无 | 输入定位信息，二次确认后调用 `attendance_deleteRecord` |
| `void ui_handleAttendanceQuery(const AttendanceList *attendance, const StudentList *students)` | `attendance`：考勤列表；`students`：学生列表 | 无 | 按学生、日期或状态查询并打印记录 |
| `void ui_handleStats(const StudentList *students, const AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | 无 | 个人出勤统计和班级出勤统计入口 |
| `void ui_handleWarning(const StudentList *students, const AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | 无 | 调用统计预警模块，显示旷课次数超标学生 |
| `void ui_handleDataIO(const StudentList *students, const AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | 无 | 数据保存、TXT 备份、备份恢复入口 |
| `void ui_handleChangeAdminPassword(void)` | 无 | 无 | 管理员口令修改入口，调用 `auth_changeAdminPassword` |

### 4.7.3 普通学生功能处理函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void ui_handleStudentSelfQuery(const Session *session, const AttendanceList *attendance, const StudentList *students)` | `session`：当前会话；`attendance`：考勤列表；`students`：学生列表 | 无 | 显示当前学号对应的全部考勤记录 |
| `void ui_handleStudentSelfStats(const Session *session, const AttendanceList *attendance, const StudentList *students)` | `session`：当前会话；`attendance`：考勤列表；`students`：学生列表 | 无 | 显示当前学号对应的出勤统计结果 |

> 普通学生菜单不提供班级整体统计入口，只能查看本人考勤与本人统计结果。

### 4.7.4 分发函数

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void ui_adminDispatch(int choice, StudentList *students, AttendanceList *attendance)` | `choice`：菜单选择；`students`：学生列表；`attendance`：考勤列表 | 无 | 根据管理员菜单选择调用对应处理函数 |
| `void ui_studentDispatch(int choice, const Session *session, const AttendanceList *attendance, const StudentList *students)` | `choice`：菜单选择；`session`：当前会话；`attendance`：考勤列表；`students`：学生列表 | 无 | 根据学生菜单选择调用对应处理函数 |
| `int ui_readMenuChoice(int min, int max)` | `min`：最小编号；`max`：最大编号 | 合法菜单编号 | 调用 `utils_readIntInRange` 读取菜单选择 |

---

## 4.8 M09 主控模块（main）

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `int main(void)` | 无 | 程序退出码 | 程序入口，调用 `app_run` |
| `static int app_run(void)` | 无 | `0` 正常结束；非 `0` 异常 | 系统主流程：初始化 → 身份识别 → 菜单循环 → 保存 → 释放资源 |
| `static void app_init(StudentList *students, AttendanceList *attendance, Session *session)` | `students`：学生列表；`attendance`：考勤列表；`session`：当前会话 | 无 | 初始化列表、加载本地数据，并调用 `auth_initAdminPassword` 加载管理员口令 |
| `static void app_cleanup(StudentList *students, AttendanceList *attendance)` | `students`：学生列表；`attendance`：考勤列表 | 无 | 释放内存资源 |
| `static int app_login(Session *session, const StudentList *students)` | `session`：当前会话；`students`：学生列表 | `1` 成功；`0` 失败 | 调用身份识别模块完成身份选择；管理员需通过本地口令校验，普通学生需通过学号校验 |
| `static void app_adminLoop(Session *session, StudentList *students, AttendanceList *attendance)` | `session`：当前会话；`students`：学生列表；`attendance`：考勤列表 | 无 | 管理员菜单循环 |
| `static void app_studentLoop(Session *session, const StudentList *students, const AttendanceList *attendance)` | `session`：当前会话；`students`：学生列表；`attendance`：考勤列表 | 无 | 普通学生菜单循环 |

---

## 5. 典型调用流程

### 5.1 系统启动流程

```text
main
 └── app_run
      ├── app_init
      │    ├── student_initList
      │    ├── attendance_initList
      │    ├── storage_loadAll
      │    │    ├── storage_loadStudents
      │    │    └── storage_loadAttendance
      │    └── auth_initAdminPassword（读取本地口令，不存在则写入默认口令）
      ├── app_login
      │    ├── auth_selectRole
      │    ├── auth_loginAdmin（仅管理员，校验本地口令）
      │    └── auth_identifyStudent（仅普通学生，校验学号）
      ├── app_adminLoop 或 app_studentLoop
      ├── storage_saveAll
      └── app_cleanup
           ├── student_freeList
           └── attendance_freeList
```

### 5.2 管理员登记考勤流程

```text
ui_handleAttendanceRegister
 ├── utils_validateDate
 ├── utils_readString（课次）
 ├── utils_validateSession（校验“第X-Y节”）
 ├── attendance_registerBatch
 │    ├── 遍历 StudentList
 │    ├── utils_readIntInRange（状态编号）
 │    ├── utils_validateStatusChoice
 │    └── attendance_addRecord
 └── utils_pause
```

### 5.3 考勤预警流程

```text
ui_handleWarning
 └── stats_getWarningList
      ├── 遍历 StudentList
      ├── stats_countTruantByStudent
      │    └── stats_computeTruant
      └── 写入 WarningItem 数组（字段名 truantCount）
 └── stats_printWarnings
```

---

## 6. 返回值与错误处理约定

| 场景 | 约定 |
|---|---|
| 多数业务函数 | 返回 `int`：`1` 成功，`0` 失败或未找到 |
| 查找函数 | 返回指针；未找到返回 `NULL` |
| 查询/删除类函数 | 返回记录数量，数量为 `0` 表示无匹配 |
| 文件读写函数 | 返回 `1` 表示读写成功；返回 `0` 表示文件打开失败或格式错误 |
| 用户输入 | 统一由 `utils` 模块读取和校验，业务函数默认接收合法参数 |
| 内存分配失败 | 内部函数返回 `0`，由上层界面提示“内存分配失败” |
| 删除/修改操作 | UI 层通过 `utils_confirm` 二次确认后再调用业务函数 |
| 程序退出 | 只有 `app_run` 负责决定是否结束程序，业务模块不直接调用 `exit` |

---

## 7. 已确认事项与待确认问题

### 7.1 已确认事项

- 学生列表和考勤列表采用 **动态数组** 实现；
- 代码物理上全部放进 **一个 `.c` 文件和一个对应 `.h` 文件**：
  - `attendance_system.h`：枚举、宏、函数声明；
  - `attendance_system.c`：函数实现；
  - 一个 `.c` 对应一个 `.h`；
- 文件名、目录名、函数名统一使用英文；
- 排序功能只保留 **按学号升序排序**，不需要按姓名排序；
- 迟到算旷课，缺勤算旷课；
- 请假次数达到 3 次及以上时计入旷课，不足 3 次时不计入旷课；
- 旷课次数大于 3 次时触发“旷课次数超标”预警；
- 出勤率只按出勤次数计算，迟到和请假均不计入出勤率；
- 课次统一采用“第1-2节”“第3-4节”等格式；
- 普通学生只能查看本人考勤记录和本人出勤统计，不能查看班级整体统计；
- 管理员登录需要输入口令，首次默认 `admin123`，支持在管理员菜单中修改并保存到 `admin_password.txt`；普通学生登录需要输入学号并校验该学号存在。

> 说明：本版将“请假三次以上”按“请假 3 次及以上（含 3 次）”处理。若你希望严格大于 3 次，只需把 `LEAVE_TRUANT_THRESHOLD` 从 `3` 改为 `4`。

### 7.2 仍需确认的问题

1. 删除学生时，是否同时删除其历史考勤记录？
2. 学生信息是否只保存学号和姓名，是否加入联系电话等字段？
3. CSV 字段中姓名是否可能出现英文逗号，是否需要设计转义规则？
4. 是否需要实现按姓名模糊查询？
5. CSV 中文编码是否需要写入 UTF-8 BOM 以保证 Excel 正常显示？
6. 是否需要单独导出 `warning.txt` 旷课超标名单？
7. 课程设计是否要求写需求分析、总体设计、详细设计、测试报告等完整文档？
8. 最终报告篇幅是否有要求，需要简版还是完整版？

---

## 8. 小结

本方案将系统逻辑上划分为 9 个模块，并进一步细化到函数级别。物理上仅保留两个文件：`attendance_system.h` 和 `attendance_system.c`。

核心设计思想是：

- `utils` 管输入和通用处理；
- `student` 管学生数据；
- `attendance` 管考勤记录；
- `stats` 管统计和旷课预警；
- `storage` 管 CSV/TXT 文件；
- `auth` 管简单身份识别；
- `ui` 管菜单和交互；
- `main` 管主流程和资源生命周期。

下一步可以在此基础上撰写 **总体设计文档**，或直接开始建立 `attendance_system.h` 和 `attendance_system.c` 两个文件骨架。
