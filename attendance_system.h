/*
 * attendance_system.h
 * 班级考勤管理系统 —— 唯一头文件
 *
 * 职责：枚举、宏、结构体类型定义、函数声明
 * 约定：一个 .c 对应一个 .h；本文件只放声明，不放实现
 * 技术：纯 C99，控制台版本，本地 CSV/TXT 文件存储
 *
 * 生成状态：骨架文件（函数体待 CodeBuddy 实现）
 */

#ifndef ATTENDANCE_SYSTEM_H
#define ATTENDANCE_SYSTEM_H

#include <stdio.h>       /* FILE：storage_writeBom / storage_stripBom 声明需要 */

/* ============================================================
 * M01 数据结构与类型定义（宏）
 * ============================================================ */

#define MAX_ID_LEN              20
#define MAX_NAME_LEN            30
#define MAX_DATE_LEN            11      /* YYYY-MM-DD + '\0' */
#define MAX_SESSION_LEN         20      /* 例如：第1-2节 */
#define WARN_THRESHOLD          3       /* 旷课次数 > 3 触发预警 */
#define LEAVE_TRUANT_THRESHOLD  3       /* 请假次数 >= 3 计入旷课 */
#define MAX_PASSWORD_LEN        32

#define SYS_NAME                 "河北环境工程学院班级考勤管理系统"
#define DEFAULT_ADMIN_USERNAME    "admin"              /* 管理员初始用户名 */
#define DEFAULT_ADMIN_PASSWORD    "admin123"           /* 管理员初始密码 */
#define DEFAULT_STUDENT_PASSWORD  "123456"             /* 学生初始密码 */
#define FILE_ADMIN_PASSWORD       "admin_password.txt" /* 管理员密码存储文件 */
#define FILE_STUDENT_PASSWORDS    "student_passwords.csv" /* 学生密码存储文件 */

#define FILE_STUDENTS           "students.csv"
#define FILE_ATTENDANCE         "attendance.csv"
#define FILE_STUDENTS_BAK       "students_backup.txt"
#define FILE_ATTENDANCE_BAK     "attendance_backup.txt"
#define FILE_SIGNIN             "signin.csv"            /* 签到/签退记录 */
#define FILE_SIGNIN_CONFIG      "signin_config.txt"     /* 签到规则配置 */
#define DEFAULT_QR_TOKEN        "CLASS-2026"
#define DEFAULT_GESTURE         "上右下左"
#define DEFAULT_LOCATION_RADIUS 100
#define SIGNIN_TIME_LEN         16
#define SIGNIN_RESULT_LEN       32
#define FILE_SIGNIN_SESSION     "signin_session.txt" /* 教师发布的签到场次 */
#define FILE_SIGNOUT_SESSION    "signout_session.txt" /* 教师发布的签退场次 */
#define SIGNIN_LATE_MINUTES     3                    /* 超过 3 分钟记为迟到 */
#define SIGNIN_ABSENT_MINUTES   5                    /* 超过 5 分钟未签到记为旷课 */
#define SIGNIN_TOKEN_LEN        48

/* ============================================================
 * M01 数据结构与类型定义（枚举）
 * ============================================================ */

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

/* ============================================================
 * M01 数据结构与类型定义（结构体）
 * ============================================================ */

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

/* 签到方式 */
typedef enum {
    SIGN_METHOD_QR = 1,      /* 二维码签到 */
    SIGN_METHOD_LOCATION,    /* 位置签到 */
    SIGN_METHOD_GESTURE,     /* 手势签到 */
    SIGN_METHOD_PHOTO        /* 拍照签到 */
} SigninMethod;

/* 签到类型 */
typedef enum {
    SIGN_TYPE_IN = 1,        /* 签到 */
    SIGN_TYPE_OUT            /* 签退 */
} SigninType;

/* 签到/签退记录 */
typedef struct {
    char date[MAX_DATE_LEN];
    char session[MAX_SESSION_LEN];
    char studentId[MAX_ID_LEN];
    int  type;                          /* SIGN_TYPE_IN / SIGN_TYPE_OUT */
    int  method;                        /* SIGN_METHOD_*，签退时为签到方式或 0 */
    char time[SIGNIN_TIME_LEN];         /* HH:MM */
    char result[SIGNIN_RESULT_LEN];     /* 成功或失败原因 */
    int  makeup;                        /* 1=教师补签记录，正常签到为 0 */
} SigninRecord;

typedef struct {
    SigninRecord *items;
    int count;
    int capacity;
} SigninList;

/* 签到规则配置 */
typedef struct {
    char qrToken[32];
    char gesture[24];
    int  locationRadius;   /* 允许签到的距离（米） */
    int  photoRequired;    /* 拍照签到是否需要照片编号 */
} SigninConfig;

/* 签到统计结果 */
typedef struct {
    int totalIn;
    int totalOut;
    int missingOut;
    int studentsPresent;
} SigninStat;

/* 教师发布的签到场次（跨进程共享，学生端只读） */
typedef struct {
    int  published;
    char date[MAX_DATE_LEN];
    char session[MAX_SESSION_LEN];
    char token[SIGNIN_TOKEN_LEN];
    long long startEpoch;   /* 发布时刻的 Unix 秒数 */
    int  refreshSec;        /* 二维码刷新频率，仅教师可设置 */
    int  method;            /* 发布方式：SIGN_METHOD_QR/LOCATION/GESTURE/PHOTO */
} SigninSession;

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * M02 ~ M08 全部函数声明（C/C++ 桥接区）
 * ============================================================ */

/* ============================================================
 * M02 通用工具模块（utils）函数声明
 * ============================================================ */

int utils_readIntInRange(const char *prompt, int min, int max);
void utils_readString(const char *prompt, char *buf, int bufSize);
int utils_readNonEmptyString(const char *prompt, char *buf, int bufSize);
int utils_validateDate(const char *date);
int utils_validateSession(const char *session);
int utils_validateStatusChoice(int choice, AttendanceStatus *outStatus);
const char *utils_statusToString(AttendanceStatus status);
AttendanceStatus utils_stringToStatus(const char *s, int *ok);
int utils_splitCsv(char *line, char *fields[], int fieldSize, int maxFields);
char *utils_trim(char *s);
int utils_confirm(const char *message);
void utils_pause(void);
void utils_clearScreen(void);

/* ============================================================
 * M03 学生管理模块（student）函数声明
 * ============================================================ */

void student_initList(StudentList *list);
void student_freeList(StudentList *list);
int student_exists(const StudentList *list, const char *id);
Student *student_findById(StudentList *list, const char *id);
int student_findByName(const StudentList *list, const char *name, StudentList *outList);
int student_add(StudentList *list, const char *id, const char *name);
int student_modifyName(StudentList *list, const char *id, const char *newName);
int student_deleteById(StudentList *list, const char *id);
void student_printOne(const Student *student);
void student_printAll(const StudentList *list);
void student_sortById(StudentList *list);
/* 说明：不提供 student_sortByName，设计已确认取消按姓名排序 */

/* ============================================================
 * M04 考勤管理模块（attendance）函数声明
 * ============================================================ */

void attendance_initList(AttendanceList *list);
void attendance_freeList(AttendanceList *list);
AttendanceRecord *attendance_findExact(AttendanceList *list, const char *date,
                                       const char *session, const char *studentId);
int attendance_addRecord(AttendanceList *list, const char *date, const char *session,
                         const char *studentId, AttendanceStatus status);
int attendance_modifyStatus(AttendanceList *list, const char *date, const char *session,
                            const char *studentId, AttendanceStatus newStatus);
int attendance_deleteRecord(AttendanceList *list, const char *date, const char *session,
                            const char *studentId);
int attendance_deleteByStudent(AttendanceList *list, const char *studentId);
int attendance_queryByStudent(const AttendanceList *list, const char *studentId,
                              AttendanceList *outList);
int attendance_queryByDate(const AttendanceList *list, const char *date,
                           AttendanceList *outList);
int attendance_queryByStatus(const AttendanceList *list, AttendanceStatus status,
                             AttendanceList *outList);
void attendance_printOne(const AttendanceRecord *record, const StudentList *students);
void attendance_printRecords(const AttendanceList *list, const StudentList *students);
int attendance_registerBatch(AttendanceList *list, const StudentList *students,
                             const char *date, const char *session);

/* ============================================================
 * M05 统计预警模块（stats）函数声明
 * ============================================================ */

int stats_calcStudent(const AttendanceList *list, const char *studentId, StudentStat *outStat);
void stats_printStudent(const Student *student, const StudentStat *stat);
int stats_calcClassByDate(const AttendanceList *list, const char *date, ClassStat *outStat);
int stats_calcClassAll(const AttendanceList *list, ClassStat *outStat);
void stats_printClass(const ClassStat *stat, const char *title);
int stats_countTruantByStudent(const AttendanceList *list, const char *studentId);
int stats_getWarningList(const StudentList *students, const AttendanceList *list,
                         WarningItem *outItems, int maxItems);
void stats_printWarnings(const WarningItem *items, int count);

/* ============================================================
 * M06 文件存储模块（storage）函数声明
 * ============================================================ */

int storage_fileExists(const char *path);
void storage_writeBom(FILE *fp);       /* 写入 UTF-8 BOM（跨模块共用） */
void storage_stripBom(char *line);     /* 去除行首 UTF-8 BOM（跨模块共用） */
int storage_loadAdminPassword(char *outPassword, int bufSize);
int storage_saveAdminPassword(const char *password);
int storage_loadStudentPassword(const char *studentId, char *outPassword, int bufSize);
int storage_saveStudentPassword(const char *studentId, const char *password);
int storage_loadStudents(const char *path, StudentList *list);
int storage_saveStudents(const char *path, const StudentList *list);
int storage_loadAttendance(const char *path, AttendanceList *list, const StudentList *students);
int storage_saveAttendance(const char *path, const AttendanceList *list);
int storage_backupStudents(const char *path, const StudentList *list);
int storage_backupAttendance(const char *path, const AttendanceList *list);
int storage_restoreStudentsFromTxt(const char *path, StudentList *list);
int storage_restoreAttendanceFromTxt(const char *path, AttendanceList *list,
                                     const StudentList *students);
int storage_loadAll(StudentList *students, AttendanceList *attendance);
int storage_saveAll(const StudentList *students, const AttendanceList *attendance);
int storage_backupAll(const StudentList *students, const AttendanceList *attendance);

/* ============================================================
 * M07 身份识别模块（auth）函数声明
 * ============================================================ */

void auth_initAdminPassword(void);
int auth_selectRole(Session *session);
int auth_verifyAdminPassword(const char *input);
int auth_verifyAdminAccount(const char *username, const char *password);
int auth_verifyStudentAccount(const StudentList *students, const char *studentId,
                              const char *password);
int auth_changeStudentPassword(const StudentList *students, const char *studentId,
                               const char *oldPassword, const char *newPassword,
                               const char *confirmPassword);
int auth_loginAdmin(void);
int auth_changeAdminPassword(void);
int auth_identifyStudent(const StudentList *students, Session *session);
int auth_changeStudentPasswordConsole(const Session *session, const StudentList *students);
int auth_isAdmin(const Session *session);
void auth_printSession(const Session *session);

/* ============================================================
 * M08 控制台界面模块（ui）函数声明
 * ============================================================ */

/* 菜单显示 */
void ui_showTitle(const char *title);
void ui_showIdentityMenu(void);
void ui_showAdminMenu(void);
void ui_showStudentMenu(const Session *session);
void ui_showMessage(const char *msg);
void ui_showError(const char *msg);

/* 管理员功能处理 */
void ui_handleStudentManage(StudentList *students, AttendanceList *attendance);
void ui_handleAddStudent(StudentList *students);
void ui_handleModifyStudent(StudentList *students);
void ui_handleDeleteStudent(StudentList *students, AttendanceList *attendance);
void ui_handleQueryStudent(const StudentList *students);
void ui_handleSortStudents(StudentList *students);
void ui_handleAttendanceRegister(AttendanceList *attendance, const StudentList *students);
void ui_handleAttendanceModify(AttendanceList *attendance, const StudentList *students);
void ui_handleAttendanceDelete(AttendanceList *attendance, const StudentList *students);
void ui_handleAttendanceQuery(const AttendanceList *attendance, const StudentList *students);
void ui_handleStats(const StudentList *students, const AttendanceList *attendance);
void ui_handleWarning(const StudentList *students, const AttendanceList *attendance);
void ui_handleDataIO(const StudentList *students, const AttendanceList *attendance);
void ui_handleChangeAdminPassword(void);

/* 普通学生功能处理 */
void ui_handleStudentSelfQuery(const Session *session, const AttendanceList *attendance,
                               const StudentList *students);
void ui_handleStudentSelfStats(const Session *session, const AttendanceList *attendance,
                               const StudentList *students);

/* 分发函数 */
void ui_adminDispatch(int choice, StudentList *students, AttendanceList *attendance);
void ui_studentDispatch(int choice, const Session *session,
                        const AttendanceList *attendance, const StudentList *students);
int ui_readMenuChoice(int min, int max);

/* ============================================================
 * M09 签到签退模块（signin）函数声明
 * ============================================================ */

void signin_initList(SigninList *list);
void signin_freeList(SigninList *list);
int  signin_addRecord(SigninList *list, const char *date, const char *session,
                      const char *studentId, int type, int method,
                      const char *time, const char *result);
int  signin_load(const char *path, SigninList *list);
int  signin_save(const char *path, const SigninList *list);
void signin_configInit(SigninConfig *cfg);
int  signin_configLoad(const char *path, SigninConfig *cfg);
int  signin_configSave(const char *path, const SigninConfig *cfg);
void signin_nowTime(char *outBuf, int bufSize);
void signin_today(char *outBuf, int bufSize);
const char *signin_methodName(int method);
const char *signin_typeName(int type);
int  signin_checkIn(SigninList *records, const StudentList *students, const SigninConfig *cfg,
                    const char *date, const char *session, const char *studentId,
                    int method, const char *input, const char *time,
                    char *outMsg, int msgSize);
int  signin_checkInSession(SigninList *records, const StudentList *students,
                           const SigninConfig *cfg, const SigninSession *session,
                           const char *date, const char *sessionName, const char *studentId,
                           int method, const char *input, const char *time,
                           char *outMsg, int msgSize);
int  signin_checkOut(SigninList *records, const StudentList *students,
                     const char *date, const char *session, const char *studentId,
                     const char *time, char *outMsg, int msgSize);
int  signin_query(const SigninList *src, const char *studentId, const char *date,
                  int type, SigninList *out);
int  signin_calcStat(const SigninList *records, const char *studentId,
                     const char *date, const char *session, SigninStat *outStat);
int  signin_pickRandomStudent(const StudentList *students, const int *picked,
                              int pickedCount, int *outIndex);

/* 教师发布签到场次与时限判定 */
void signin_sessionInit(SigninSession *s);
int  signin_sessionPublish(const char *path, const SigninSession *s);
int  signin_sessionLoad(const char *path, SigninSession *s);
int  signin_sessionClear(const char *path);
int  signin_sessionElapsedMinutes(const SigninSession *s); /* <0 表示未发布 */
int  signin_sessionLate(const SigninSession *s);
int  signin_sessionExpired(const SigninSession *s);

/* 教师补签、状态修改与超时标记旷课（makeup=1 表示教师补签记录） */
int  signin_manualCheckIn(SigninList *records, const StudentList *students,
                          const char *date, const char *session, const char *studentId,
                          const char *time, const char *result, int makeup,
                          char *outMsg, int msgSize);
int  signin_setResult(SigninList *records, const char *date, const char *session,
                      const char *studentId, const char *result);
int  signin_manualCheckOut(SigninList *records, const StudentList *students,
                           const char *date, const char *session, const char *studentId,
                           const char *time, const char *result, int makeup,
                           char *outMsg, int msgSize);
int  signin_setOutResult(SigninList *records, const char *date, const char *session,
                         const char *studentId, const char *result);
int  signin_markAbsent(SigninList *records, const StudentList *students,
                       const char *date, const char *session, const char *time);

#ifdef __cplusplus
}
#endif

/* main 中的静态函数不对外声明，仅在本 .c 内部使用：
 * app_run / app_init / app_cleanup / app_login / app_adminLoop / app_studentLoop */

#endif /* ATTENDANCE_SYSTEM_H */
