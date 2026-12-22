/*
 * utils.c
 * 班级考勤管理系统 —— M02 通用工具模块（utils）实现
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
 * M02 通用工具模块（utils）实现
 * ============================================================ */

int utils_readIntInRange(const char *prompt, int min, int max)
{
    int value;
    char line[128];
    char extra;
    int n;

    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            continue;
        }
        n = sscanf(line, " %d %c", &value, &extra);
        if ((n == 1 || (n == 2 && extra == '\n')) && value >= min && value <= max) {
            return value;
        }
        printf("输入无效，请输入 %d~%d 之间的整数。\n", min, max);
    }
}

void utils_readString(const char *prompt, char *buf, int bufSize)
{
    int len;

    if (buf == NULL || bufSize <= 0) {
        return;
    }
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, bufSize, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    /* 输入超长时丢弃本行剩余内容 */
    if (strchr(buf, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* 空循环：丢弃多余字符 */
        }
    }
    len = (int)strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
}

int utils_readNonEmptyString(const char *prompt, char *buf, int bufSize)
{
    utils_readString(prompt, buf, bufSize);
    utils_trim(buf);
    if (buf[0] == '\0') {
        return 0;
    }
    return 1;
}

int utils_validateDate(const char *date)
{
    int year, month, day;
    int i;
    static const int daysInMonth[12] = {31, 28, 31, 30, 31, 30,
                                        31, 31, 30, 31, 30, 31};

    if (date == NULL || strlen(date) != 10) {
        return 0;
    }
    if (date[4] != '-' || date[7] != '-') {
        return 0;
    }
    for (i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!isdigit((unsigned char)date[i])) {
            return 0;
        }
    }
    year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
           (date[2] - '0') * 10 + (date[3] - '0');
    month = (date[5] - '0') * 10 + (date[6] - '0');
    day = (date[8] - '0') * 10 + (date[9] - '0');

    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
        return day >= 1 && day <= 29;
    }
    return day >= 1 && day <= daysInMonth[month - 1];
}

int utils_validateSession(const char *session)
{
    int x = 0;
    int y = 0;
    char extra;
    int n;

    if (session == NULL) {
        return 0;
    }
    n = sscanf(session, "第%d-%d节%c", &x, &y, &extra);
    if (n != 2) {
        return 0;
    }
    return x >= 1 && x <= 12 && y >= 1 && y <= 12 && x < y;
}

int utils_validateStatusChoice(int choice, AttendanceStatus *outStatus)
{
    if (outStatus == NULL) {
        return 0;
    }
    switch (choice) {
        case 1:
            *outStatus = ST_PRESENT;
            return 1;
        case 2:
            *outStatus = ST_LATE;
            return 1;
        case 3:
            *outStatus = ST_ABSENT;
            return 1;
        case 4:
            *outStatus = ST_LEAVE;
            return 1;
        default:
            return 0;
    }
}

const char *utils_statusToString(AttendanceStatus status)
{
    switch (status) {
        case ST_PRESENT:
            return "出勤";
        case ST_LATE:
            return "迟到";
        case ST_ABSENT:
            return "缺勤";
        case ST_LEAVE:
            return "请假";
        default:
            return "未知";
    }
}

AttendanceStatus utils_stringToStatus(const char *s, int *ok)
{
    if (ok != NULL) {
        *ok = 0;
    }
    if (s == NULL) {
        return ST_PRESENT;
    }
    if (strcmp(s, "出勤") == 0) {
        if (ok != NULL) {
            *ok = 1;
        }
        return ST_PRESENT;
    }
    if (strcmp(s, "迟到") == 0) {
        if (ok != NULL) {
            *ok = 1;
        }
        return ST_LATE;
    }
    if (strcmp(s, "缺勤") == 0) {
        if (ok != NULL) {
            *ok = 1;
        }
        return ST_ABSENT;
    }
    if (strcmp(s, "请假") == 0) {
        if (ok != NULL) {
            *ok = 1;
        }
        return ST_LEAVE;
    }
    return ST_PRESENT;
}

int utils_splitCsv(char *line, char *fields[], int fieldSize, int maxFields)
{
    int count = 0;
    char *p;
    char *start;

    if (line == NULL || fields == NULL || fieldSize <= 0 || maxFields <= 0) {
        return 0;
    }
    (void)fieldSize; /* 调用方保证每个字段缓冲区足够大 */

    p = line;
    start = line;
    while (1) {
        if (count >= maxFields) {
            break;
        }
        fields[count] = start;
        ++count;
        while (*p != '\0' && *p != ',' && *p != '\n' && *p != '\r') {
            ++p;
        }
        if (*p == '\0' || *p == '\n' || *p == '\r') {
            break;
        }
        *p = '\0';
        ++p;
        start = p;
    }
    return count;
}

char *utils_trim(char *s)
{
    char *end;

    if (s == NULL) {
        return s;
    }
    while (*s != '\0' && isspace((unsigned char)*s)) {
        ++s;
    }
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)*(end - 1))) {
        --end;
    }
    *end = '\0';
    return s;
}

int utils_confirm(const char *message)
{
    char buf[16];

    printf("%s", message);
    utils_readString("", buf, sizeof(buf));
    utils_trim(buf);
    if (strcmp(buf, "y") == 0 || strcmp(buf, "Y") == 0 ||
        strcmp(buf, "yes") == 0 || strcmp(buf, "YES") == 0 ||
        strcmp(buf, "1") == 0) {
        return 1;
    }
    return 0;
}

void utils_pause(void)
{
    int ch;

    printf("按回车键继续...");
    fflush(stdout);
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* 空循环：等待用户按回车 */
    }
}

void utils_clearScreen(void)
{
    system("cls");
}

