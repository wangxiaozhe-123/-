/*
 * signin.c
 * 班级考勤管理系统 —— M09 签到签退模块（signin）实现
 * 技术：纯 C99，共用 attendance_system.h 中的类型与函数声明
 */

#include "attendance_system.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* Windows 平台：用于把控制台代码页切到 UTF-8，避免中文乱码。
 * 用 _WIN32 条件编译保护，非 Windows 平台自动跳过，保持可移植性。 */
#ifdef _WIN32
#include <windows.h>
#endif

/* ============================================================
 * M09 签到签退模块（signin）实现
 * 纯本地离线模拟：二维码/位置/手势/拍照四类签到均按业务规则校验，
 * 结果写入 signin.csv；不依赖网络、摄像头或定位硬件。
 * ============================================================ */

void signin_initList(SigninList *list)
{
    if (list == NULL) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void signin_freeList(SigninList *list)
{
    if (list == NULL) {
        return;
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int signin_addRecord(SigninList *list, const char *date, const char *session,
                     const char *studentId, int type, int method,
                     const char *time, const char *result)
{
    SigninRecord *grown;
    int newCap;

    if (list == NULL || date == NULL || session == NULL || studentId == NULL ||
        result == NULL) {
        return 0;
    }
    if (list->count >= list->capacity) {
        newCap = (list->capacity == 0) ? 16 : list->capacity * 2;
        grown = (SigninRecord *)realloc(list->items, (size_t)newCap * sizeof(SigninRecord));
        if (grown == NULL) {
            return 0;
        }
        list->items = grown;
        list->capacity = newCap;
    }
    snprintf(list->items[list->count].date, MAX_DATE_LEN, "%s", date);
    snprintf(list->items[list->count].session, MAX_SESSION_LEN, "%s", session);
    snprintf(list->items[list->count].studentId, MAX_ID_LEN, "%s", studentId);
    list->items[list->count].type = type;
    list->items[list->count].method = method;
    snprintf(list->items[list->count].time, SIGNIN_TIME_LEN, "%s",
             time != NULL ? time : "--:--");
    snprintf(list->items[list->count].result, SIGNIN_RESULT_LEN, "%s", result);
    list->items[list->count].makeup = 0;
    ++list->count;
    return 1;
}

const char *signin_methodName(int method)
{
    switch (method) {
        case SIGN_METHOD_QR:       return "二维码";
        case SIGN_METHOD_LOCATION: return "位置";
        case SIGN_METHOD_GESTURE:  return "手势";
        case SIGN_METHOD_PHOTO:    return "拍照";
        default:                   return "—";
    }
}

const char *signin_typeName(int type)
{
    return (type == SIGN_TYPE_OUT) ? "签退" : "签到";
}

static int signin_methodFromName(const char *name)
{
    if (strcmp(name, "二维码") == 0) return SIGN_METHOD_QR;
    if (strcmp(name, "位置") == 0)   return SIGN_METHOD_LOCATION;
    if (strcmp(name, "手势") == 0)   return SIGN_METHOD_GESTURE;
    if (strcmp(name, "拍照") == 0)   return SIGN_METHOD_PHOTO;
    return 0;
}

int signin_load(const char *path, SigninList *list)
{
    FILE *fp;
    char line[512];

    if (path == NULL || list == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0; /* 首次运行文件不存在，视为空记录 */
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[10];
        int n;
        int type, method;

        storage_stripBom(line);
        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        n = utils_splitCsv(line, fields, 128, 10);
        if (n < 7) {
            continue;
        }
        utils_trim(fields[0]);
        utils_trim(fields[1]);
        utils_trim(fields[2]);
        utils_trim(fields[3]);
        utils_trim(fields[4]);
        utils_trim(fields[5]);
        utils_trim(fields[6]);
        if (strcmp(fields[0], "日期") == 0) {
            continue; /* 跳过表头 */
        }
        type = (strcmp(fields[3], "签退") == 0) ? SIGN_TYPE_OUT : SIGN_TYPE_IN;
        method = signin_methodFromName(fields[4]);
        signin_addRecord(list, fields[0], fields[1], fields[2],
                         type, method, fields[5], fields[6]);
        if (n >= 8 && list->count > 0 &&
            strcmp(fields[7], "教师补签") == 0) {
            list->items[list->count - 1].makeup = 1;
        }
    }
    fclose(fp);
    return 1;
}

int signin_save(const char *path, const SigninList *list)
{
    FILE *fp;
    int i;

    if (path == NULL || list == NULL) {
        return 0;
    }
    fp = fopen(path, "w");
    if (fp == NULL) {
        return 0;
    }
    storage_writeBom(fp);
    fprintf(fp, "日期,课次,学号,类型,方式,时间,结果,补签标记\n");
    for (i = 0; i < list->count; ++i) {
        const SigninRecord *r = &list->items[i];
        fprintf(fp, "%s,%s,%s,%s,%s,%s,%s,%s\n",
                r->date, r->session, r->studentId,
                signin_typeName(r->type), signin_methodName(r->method),
                r->time, r->result, r->makeup ? "教师补签" : "");
    }
    fclose(fp);
    return 1;
}

void signin_configInit(SigninConfig *cfg)
{
    if (cfg == NULL) {
        return;
    }
    snprintf(cfg->qrToken, sizeof(cfg->qrToken), "%s", DEFAULT_QR_TOKEN);
    snprintf(cfg->gesture, sizeof(cfg->gesture), "%s", DEFAULT_GESTURE);
    cfg->locationRadius = DEFAULT_LOCATION_RADIUS;
    cfg->photoRequired = 1;
}

int signin_configLoad(const char *path, SigninConfig *cfg)
{
    FILE *fp;
    char line[256];
    int loaded = 0;

    if (cfg == NULL) {
        return 0;
    }
    signin_configInit(cfg);
    if (path == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *eq;
        storage_stripBom(line);
        utils_trim(line);
        eq = strchr(line, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        utils_trim(line);
        utils_trim(eq + 1);
        if (strcmp(line, "qrToken") == 0 && eq[1] != '\0') {
            snprintf(cfg->qrToken, sizeof(cfg->qrToken), "%s", eq + 1);
            loaded = 1;
        } else if (strcmp(line, "gesture") == 0 && eq[1] != '\0') {
            snprintf(cfg->gesture, sizeof(cfg->gesture), "%s", eq + 1);
            loaded = 1;
        } else if (strcmp(line, "locationRadius") == 0) {
            int v = atoi(eq + 1);
            if (v > 0 && v <= 5000) {
                cfg->locationRadius = v;
                loaded = 1;
            }
        } else if (strcmp(line, "photoRequired") == 0) {
            cfg->photoRequired = (atoi(eq + 1) != 0) ? 1 : 0;
            loaded = 1;
        }
    }
    fclose(fp);
    return loaded;
}

int signin_configSave(const char *path, const SigninConfig *cfg)
{
    FILE *fp;

    if (path == NULL || cfg == NULL) {
        return 0;
    }
    fp = fopen(path, "w");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "qrToken=%s\n", cfg->qrToken);
    fprintf(fp, "gesture=%s\n", cfg->gesture);
    fprintf(fp, "locationRadius=%d\n", cfg->locationRadius);
    fprintf(fp, "photoRequired=%d\n", cfg->photoRequired ? 1 : 0);
    fclose(fp);
    return 1;
}

/* ---------- 教师发布签到场次与时限 ---------- */
void signin_sessionInit(SigninSession *s)
{
    if (s == NULL) {
        return;
    }
    memset(s, 0, sizeof(*s));
    s->published = 0;
    s->startEpoch = 0;
    s->refreshSec = 10;
    s->method = SIGN_METHOD_QR;
}

int signin_sessionPublish(const char *path, const SigninSession *s)
{
    FILE *fp;
    if (path == NULL || s == NULL || !s->published) {
        return 0;
    }
    fp = fopen(path, "w");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "published=1\n");
    fprintf(fp, "date=%s\n", s->date);
    fprintf(fp, "session=%s\n", s->session);
    fprintf(fp, "token=%s\n", s->token);
    fprintf(fp, "startEpoch=%lld\n", s->startEpoch);
    fprintf(fp, "refreshSec=%d\n", s->refreshSec);
    fprintf(fp, "method=%d\n", s->method);
    fclose(fp);
    return 1;
}

int signin_sessionLoad(const char *path, SigninSession *s)
{
    FILE *fp;
    char line[256];
    int loaded = 0;

    signin_sessionInit(s);
    if (path == NULL || s == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *eq;
        storage_stripBom(line);
        utils_trim(line);
        eq = strchr(line, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        utils_trim(line);
        utils_trim(eq + 1);
        if (strcmp(line, "published") == 0) {
            s->published = (atoi(eq + 1) != 0) ? 1 : 0;
            loaded = 1;
        } else if (strcmp(line, "date") == 0) {
            snprintf(s->date, MAX_DATE_LEN, "%s", eq + 1);
        } else if (strcmp(line, "session") == 0) {
            snprintf(s->session, MAX_SESSION_LEN, "%s", eq + 1);
        } else if (strcmp(line, "token") == 0) {
            snprintf(s->token, SIGNIN_TOKEN_LEN, "%s", eq + 1);
        } else if (strcmp(line, "startEpoch") == 0) {
            s->startEpoch = strtoll(eq + 1, NULL, 10);
        } else if (strcmp(line, "refreshSec") == 0) {
            int v = atoi(eq + 1);
            s->refreshSec = (v >= 0 && v <= 60) ? v : 10;
        } else if (strcmp(line, "method") == 0) {
            int v = atoi(eq + 1);
            s->method = (v >= SIGN_METHOD_QR && v <= SIGN_METHOD_PHOTO) ? v : SIGN_METHOD_QR;
        }
    }
    fclose(fp);
    if (!s->published || s->startEpoch <= 0 || s->token[0] == '\0') {
        signin_sessionInit(s);
        return 0;
    }
    return loaded;
}

int signin_sessionClear(const char *path)
{
    if (path == NULL) {
        return 0;
    }
    if (remove(path) == 0) {
        return 1;
    }
    return 0;
}

int signin_sessionElapsedMinutes(const SigninSession *s)
{
    long long elapsed;
    if (s == NULL || !s->published || s->startEpoch <= 0) {
        return -1;
    }
    elapsed = (long long)time(NULL) - s->startEpoch;
    if (elapsed < 0) {
        elapsed = 0;
    }
    return (int)(elapsed / 60);
}

int signin_sessionLate(const SigninSession *s)
{
    int min = signin_sessionElapsedMinutes(s);
    return min >= 0 && min > SIGNIN_LATE_MINUTES;
}

int signin_sessionExpired(const SigninSession *s)
{
    int min = signin_sessionElapsedMinutes(s);
    return min >= 0 && min > SIGNIN_ABSENT_MINUTES;
}

/* ---------- 教师补签 / 修改状态 / 超时旷课 ---------- */
static int signin_hasSuccess(const SigninList *records, const char *date,
                             const char *session, const char *studentId, int type);
static int signin_hasInRecord(const SigninList *records, const char *date,
                              const char *session, const char *studentId);
static int signin_hasAbsent(const SigninList *records, const char *date,
                            const char *session, const char *studentId);

int signin_manualCheckIn(SigninList *records, const StudentList *students,
                         const char *date, const char *session, const char *studentId,
                         const char *time, const char *result, int makeup,
                         char *outMsg, int msgSize)
{
    if (records == NULL || students == NULL || date == NULL || session == NULL ||
        studentId == NULL || result == NULL) {
        return 0;
    }
    if (!student_exists(students, studentId)) {
        if (outMsg != NULL && msgSize > 0) {
            snprintf(outMsg, msgSize, "未找到该学号");
        }
        return 0;
    }
    if (signin_hasInRecord(records, date, session, studentId)) {
        if (outMsg != NULL && msgSize > 0) {
            snprintf(outMsg, msgSize, "该学生本节已有签到记录，请使用「修改状态」");
        }
        return 0;
    }
    if (!signin_addRecord(records, date, session, studentId,
                          SIGN_TYPE_IN, 0, time, result)) {
        if (outMsg != NULL && msgSize > 0) {
            snprintf(outMsg, msgSize, "补签记录写入失败");
        }
        return 0;
    }
    if (makeup && records->count > 0) {
        records->items[records->count - 1].makeup = 1;
    }
    if (outMsg != NULL && msgSize > 0) {
        snprintf(outMsg, msgSize, makeup ? "教师补签成功：%s" : "补签成功：%s", result);
    }
    return 1;
}

int signin_setResult(SigninList *records, const char *date, const char *session,
                     const char *studentId, const char *result)
{
    int i, found = -1;
    if (records == NULL || date == NULL || session == NULL ||
        studentId == NULL || result == NULL) {
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        if (r->type != SIGN_TYPE_IN || strcmp(r->date, date) != 0 ||
            strcmp(r->session, session) != 0 || strcmp(r->studentId, studentId) != 0) {
            continue;
        }
        found = i;  /* 取最后一条，便于覆盖同课次多次记录 */
    }
    if (found < 0) {
        return 0;
    }
    snprintf(records->items[found].result, SIGNIN_RESULT_LEN, "%s", result);
    /* 教师把状态改为「签到」（成功）即视作教师补签，显示「教师补签」 */
    records->items[found].makeup = (strcmp(result, "成功") == 0) ? 1 : 0;
    return 1;
}

int signin_manualCheckOut(SigninList *records, const StudentList *students,
                          const char *date, const char *session, const char *studentId,
                          const char *time, const char *result, int makeup,
                          char *outMsg, int msgSize)
{
    int i;
    if (records == NULL || students == NULL || date == NULL || session == NULL ||
        studentId == NULL || result == NULL) {
        return 0;
    }
    if (!student_exists(students, studentId)) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "未找到该学号");
        return 0;
    }
    if (!signin_hasSuccess(records, date, session, studentId, SIGN_TYPE_IN)) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "该学生本节未有效签到，不能签退");
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        if (r->type == SIGN_TYPE_OUT && strcmp(r->date, date) == 0 &&
            strcmp(r->session, session) == 0 && strcmp(r->studentId, studentId) == 0) {
            if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "该学生本节已有签退记录，请直接修改状态");
            return 0;
        }
    }
    if (!signin_addRecord(records, date, session, studentId,
                          SIGN_TYPE_OUT, 0, time, result)) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "补签退记录写入失败");
        return 0;
    }
    if (makeup && records->count > 0) {
        records->items[records->count - 1].makeup = 1;
    }
    if (outMsg != NULL && msgSize > 0) {
        snprintf(outMsg, msgSize, makeup ? "教师补签退成功：%s" : "补签退成功：%s", result);
    }
    return 1;
}

int signin_setOutResult(SigninList *records, const char *date, const char *session,
                        const char *studentId, const char *result)
{
    int i, found = -1;
    if (records == NULL || date == NULL || session == NULL ||
        studentId == NULL || result == NULL) {
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        if (r->type != SIGN_TYPE_OUT || strcmp(r->date, date) != 0 ||
            strcmp(r->session, session) != 0 || strcmp(r->studentId, studentId) != 0) {
            continue;
        }
        found = i;
    }
    if (found < 0) {
        return 0;
    }
    snprintf(records->items[found].result, SIGNIN_RESULT_LEN, "%s", result);
    records->items[found].makeup = (strcmp(result, "成功") == 0) ? 1 : 0;
    return 1;
}

int signin_markAbsent(SigninList *records, const StudentList *students,
                      const char *date, const char *session, const char *time)
{
    int i, marked = 0;
    if (records == NULL || students == NULL || date == NULL || session == NULL) {
        return 0;
    }
    for (i = 0; i < students->count; ++i) {
        const char *sid = students->items[i].id;
        if (signin_hasSuccess(records, date, session, sid, SIGN_TYPE_IN) ||
            signin_hasAbsent(records, date, session, sid)) {
            continue;
        }
        if (signin_addRecord(records, date, session, sid, SIGN_TYPE_IN, 0, time, "旷课")) {
            ++marked;
        }
    }
    return marked;
}

void signin_nowTime(char *outBuf, int bufSize)
{
    time_t now = time(NULL);
    struct tm *tmInfo = localtime(&now);

    if (outBuf == NULL || bufSize <= 0) {
        return;
    }
    if (tmInfo == NULL) {
        snprintf(outBuf, bufSize, "--:--");
        return;
    }
    snprintf(outBuf, bufSize, "%02d:%02d", tmInfo->tm_hour, tmInfo->tm_min);
}

void signin_today(char *outBuf, int bufSize)
{
    time_t now = time(NULL);
    struct tm *tmInfo = localtime(&now);

    if (outBuf == NULL || bufSize <= 0) {
        return;
    }
    if (tmInfo == NULL) {
        snprintf(outBuf, bufSize, "2000-01-01");
        return;
    }
    snprintf(outBuf, bufSize, "%04d-%02d-%02d",
             tmInfo->tm_year + 1900, tmInfo->tm_mon + 1, tmInfo->tm_mday);
}

/* 查找同一日期、课次、学号下有效签到的指定类型记录（迟到视为已签到） */
static int signin_hasSuccess(const SigninList *records, const char *date,
                             const char *session, const char *studentId, int type)
{
    int i;
    if (records == NULL) {
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        int okResult = (type == SIGN_TYPE_IN) ?
            (strcmp(r->result, "成功") == 0 || strcmp(r->result, "迟到") == 0) :
            (strcmp(r->result, "成功") == 0);
        if (r->type == type && okResult &&
            strcmp(r->date, date) == 0 && strcmp(r->session, session) == 0 &&
            strcmp(r->studentId, studentId) == 0) {
            return 1;
        }
    }
    return 0;
}

/* 查找同一日期、课次、学号下任意签到记录（含旷课/迟到/失败原因） */
static int signin_hasInRecord(const SigninList *records, const char *date,
                              const char *session, const char *studentId)
{
    int i;
    if (records == NULL) {
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        if (r->type == SIGN_TYPE_IN &&
            strcmp(r->date, date) == 0 && strcmp(r->session, session) == 0 &&
            strcmp(r->studentId, studentId) == 0) {
            return 1;
        }
    }
    return 0;
}

/* 查找同一日期、课次、学号下是否已记旷课 */
static int signin_hasAbsent(const SigninList *records, const char *date,
                            const char *session, const char *studentId)
{
    int i;
    if (records == NULL) {
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        if (r->type == SIGN_TYPE_IN && strcmp(r->result, "旷课") == 0 &&
            strcmp(r->date, date) == 0 && strcmp(r->session, session) == 0 &&
            strcmp(r->studentId, studentId) == 0) {
            return 1;
        }
    }
    return 0;
}

static int signin_checkInCore(SigninList *records, const StudentList *students, const SigninConfig *cfg,
                              const char *date, const char *session, const char *studentId,
                              int method, const char *input, const char *time,
                              const char *result, char *outMsg, int msgSize)
{
    char reason[64];
    char okMsg[128];
    int ok = 0;

    if (records == NULL || students == NULL || cfg == NULL || input == NULL ||
        date == NULL || session == NULL || studentId == NULL) {
        return 0;
    }
#define SIGNIN_MSG(text) do { if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "%s", text); } while (0)
#define SIGNIN_FAIL(text) do { \
    snprintf(reason, sizeof(reason), "%s", text); \
    signin_addRecord(records, date, session, studentId, SIGN_TYPE_IN, method, time, reason); \
    SIGNIN_MSG(text); \
    return 0; \
} while (0)

    if (!utils_validateDate(date)) {
        SIGNIN_MSG("日期格式应为 YYYY-MM-DD");
        return 0;
    }
    if (!utils_validateSession(session)) {
        SIGNIN_MSG("课次格式应为 第X-Y节");
        return 0;
    }
    if (!student_exists(students, studentId)) {
        SIGNIN_MSG("未找到该学号");
        return 0;
    }
    if (signin_hasSuccess(records, date, session, studentId, SIGN_TYPE_IN)) {
        SIGNIN_MSG("该学生本节已签到，请勿重复签到");
        return 0;
    }
    switch (method) {
        case SIGN_METHOD_QR:
            ok = (strcmp(input, cfg->qrToken) == 0);
            if (!ok) SIGNIN_FAIL("二维码不匹配或已过期");
            break;
        case SIGN_METHOD_LOCATION: {
            double meters = atof(input);
            ok = (meters >= 0.0 && meters <= (double)cfg->locationRadius);
            if (!ok) {
                snprintf(reason, sizeof(reason), "距离超出范围（限 %d 米）", cfg->locationRadius);
                signin_addRecord(records, date, session, studentId, SIGN_TYPE_IN, method, time, reason);
                SIGNIN_MSG(reason);
                return 0;
            }
            break;
        }
        case SIGN_METHOD_GESTURE:
            ok = (strcmp(input, cfg->gesture) == 0);
            if (!ok) SIGNIN_FAIL("手势图案不正确");
            break;
        case SIGN_METHOD_PHOTO:
            ok = (input[0] != '\0');
            if (ok && cfg->photoRequired && strstr(input, "photo_") == NULL) {
                ok = 0;
            }
            if (!ok) SIGNIN_FAIL("照片编号无效或未完成拍照");
            break;
        default:
            SIGNIN_MSG("未知签到方式");
            return 0;
    }
    signin_addRecord(records, date, session, studentId, SIGN_TYPE_IN, method, time, result);
    if (strcmp(result, "迟到") == 0) {
        snprintf(okMsg, sizeof(okMsg), "签到成功（迟到：超过 %d 分钟）", SIGNIN_LATE_MINUTES);
        SIGNIN_MSG(okMsg);
    } else {
        SIGNIN_MSG("签到成功");
    }
#undef SIGNIN_MSG
#undef SIGNIN_FAIL
    return 1;
}

int signin_checkIn(SigninList *records, const StudentList *students, const SigninConfig *cfg,
                   const char *date, const char *session, const char *studentId,
                   int method, const char *input, const char *time,
                   char *outMsg, int msgSize)
{
    return signin_checkInCore(records, students, cfg, date, session, studentId,
                              method, input, time, "成功", outMsg, msgSize);
}

int signin_checkInSession(SigninList *records, const StudentList *students,
                          const SigninConfig *cfg, const SigninSession *session,
                          const char *date, const char *sessionName, const char *studentId,
                          int method, const char *input, const char *time,
                          char *outMsg, int msgSize)
{
    int matched;
    const char *result;

    if (records == NULL || students == NULL || cfg == NULL || date == NULL ||
        sessionName == NULL || studentId == NULL) {
        return 0;
    }
    matched = (session != NULL && session->published &&
               strcmp(date, session->date) == 0 && strcmp(sessionName, session->session) == 0);
    if (!matched) {
        return signin_checkInCore(records, students, cfg, date, sessionName, studentId,
                                  method, input, time, "成功", outMsg, msgSize);
    }
    if (signin_sessionExpired(session)) {
        if (!signin_hasSuccess(records, date, sessionName, studentId, SIGN_TYPE_IN) &&
            !signin_hasAbsent(records, date, sessionName, studentId)) {
            signin_addRecord(records, date, sessionName, studentId,
                             SIGN_TYPE_IN, method, time, "旷课");
        }
        if (outMsg != NULL && msgSize > 0) {
            snprintf(outMsg, msgSize, "签到已截止（超过 %d 分钟），本节记旷课", SIGNIN_ABSENT_MINUTES);
        }
        return 0;
    }
    /* 学生扫码读到的是教师发布的动态码，校验时归一到内部基础密钥 */
    if (method == SIGN_METHOD_QR && input != NULL &&
        strcmp(input, cfg->qrToken) != 0 && strcmp(input, session->token) == 0) {
        input = cfg->qrToken;
    }
    result = signin_sessionLate(session) ? "迟到" : "成功";
    return signin_checkInCore(records, students, cfg, date, sessionName, studentId,
                              method, input, time, result, outMsg, msgSize);
}

int signin_checkOut(SigninList *records, const StudentList *students,
                    const char *date, const char *session, const char *studentId,
                    const char *time, char *outMsg, int msgSize)
{
    int i, method = 0;

    if (records == NULL || students == NULL || date == NULL ||
        session == NULL || studentId == NULL) {
        return 0;
    }
    if (!utils_validateDate(date) || !utils_validateSession(session)) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "日期或课次格式不正确");
        return 0;
    }
    if (!student_exists(students, studentId)) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "未找到该学号");
        return 0;
    }
    if (signin_hasSuccess(records, date, session, studentId, SIGN_TYPE_OUT)) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "该学生本节已签退");
        return 0;
    }
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        if (r->type == SIGN_TYPE_IN &&
            (strcmp(r->result, "成功") == 0 || strcmp(r->result, "迟到") == 0) &&
            strcmp(r->date, date) == 0 && strcmp(r->session, session) == 0 &&
            strcmp(r->studentId, studentId) == 0) {
            method = r->method;
            break;
        }
    }
    if (method == 0) {
        if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "未找到本节签到记录，不能签退");
        return 0;
    }
    signin_addRecord(records, date, session, studentId, SIGN_TYPE_OUT, method, time, "成功");
    if (outMsg != NULL && msgSize > 0) snprintf(outMsg, msgSize, "签退成功");
    return 1;
}

int signin_query(const SigninList *src, const char *studentId, const char *date,
                 int type, SigninList *out)
{
    int i;
    if (src == NULL || out == NULL) {
        return 0;
    }
    for (i = 0; i < src->count; ++i) {
        const SigninRecord *r = &src->items[i];
        if (studentId != NULL && studentId[0] != '\0' &&
            strcmp(r->studentId, studentId) != 0) {
            continue;
        }
        if (date != NULL && date[0] != '\0' && strcmp(r->date, date) != 0) {
            continue;
        }
        if (type > 0 && r->type != type) {
            continue;
        }
        signin_addRecord(out, r->date, r->session, r->studentId,
                         r->type, r->method, r->time, r->result);
    }
    return out->count;
}

int signin_calcStat(const SigninList *records, const char *studentId,
                    const char *date, const char *session, SigninStat *outStat)
{
    int i, j;
    if (records == NULL || outStat == NULL) {
        return 0;
    }
    outStat->totalIn = 0;
    outStat->totalOut = 0;
    outStat->missingOut = 0;
    outStat->studentsPresent = 0;
    for (i = 0; i < records->count; ++i) {
        const SigninRecord *r = &records->items[i];
        int matched = 1;
        if (strcmp(r->result, "成功") != 0) {
            continue;
        }
        if (studentId != NULL && studentId[0] != '\0' &&
            strcmp(r->studentId, studentId) != 0) {
            matched = 0;
        }
        if (date != NULL && date[0] != '\0' && strcmp(r->date, date) != 0) {
            matched = 0;
        }
        if (session != NULL && session[0] != '\0' && strcmp(r->session, session) != 0) {
            matched = 0;
        }
        if (!matched) {
            continue;
        }
        if (r->type == SIGN_TYPE_IN) {
            int seen = 0;
            ++outStat->totalIn;
            for (j = 0; j < i; ++j) {
                const SigninRecord *p = &records->items[j];
                if (p->type == SIGN_TYPE_IN && strcmp(p->result, "成功") == 0 &&
                    strcmp(p->studentId, r->studentId) == 0 &&
                    strcmp(p->date, r->date) == 0 &&
                    strcmp(p->session, r->session) == 0) {
                    seen = 1;
                    break;
                }
            }
            if (!seen) {
                ++outStat->studentsPresent;
            }
        } else if (r->type == SIGN_TYPE_OUT) {
            ++outStat->totalOut;
        }
    }
    outStat->missingOut = outStat->totalIn - outStat->totalOut;
    if (outStat->missingOut < 0) {
        outStat->missingOut = 0;
    }
    return 1;
}

int signin_pickRandomStudent(const StudentList *students, const int *picked,
                             int pickedCount, int *outIndex)
{
    int avail, k, i, seen = 0;
    if (students == NULL || students->count <= 0 || outIndex == NULL ||
        pickedCount < 0) {
        return 0;
    }
    avail = students->count - pickedCount;
    if (avail <= 0) {
        return 0;
    }
    k = rand() % avail;
    for (i = 0; i < students->count; ++i) {
        int j, isPicked = 0;
        for (j = 0; j < pickedCount; ++j) {
            if (picked[j] == i) {
                isPicked = 1;
                break;
            }
        }
        if (!isPicked) {
            if (seen == k) {
                *outIndex = i;
                return 1;
            }
            ++seen;
        }
    }
    return 0;
}
