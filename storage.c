/*
 * storage.c
 * 班级考勤管理系统 —— M06 文件存储模块（storage）实现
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
 * M06 文件存储模块（storage）实现
 * ============================================================ */

/* 内部函数：写入 UTF-8 BOM，便于 Excel 正确识别中文 */
void storage_writeBom(FILE *fp)
{
    if (fp == NULL) {
        return;
    }
    fputc(0xEF, fp);
    fputc(0xBB, fp);
    fputc(0xBF, fp);
}

/* 内部函数：去掉行首可能存在的 UTF-8 BOM */
void storage_stripBom(char *line)
{
    if (line == NULL) {
        return;
    }
    if ((unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB &&
        (unsigned char)line[2] == 0xBF) {
        memmove(line, line + 3, strlen(line) - 2);
    }
}

int storage_fileExists(const char *path)
{
    FILE *fp;

    if (path == NULL) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return 0;
    }
    fclose(fp);
    return 1;
}

int storage_loadAdminPassword(char *outPassword, int bufSize)
{
    FILE *fp;
    char line[MAX_PASSWORD_LEN + 16];

    if (outPassword == NULL || bufSize <= 0) {
        return 0;
    }
    outPassword[0] = '\0';
    fp = fopen(FILE_ADMIN_PASSWORD, "r");
    if (fp == NULL) {
        return 0;
    }
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    storage_stripBom(line);
    utils_trim(line);
    if (line[0] == '\0') {
        return 0;
    }
    snprintf(outPassword, bufSize, "%s", line);
    return 1;
}

int storage_saveAdminPassword(const char *password)
{
    FILE *fp;

    if (password == NULL) {
        return 0;
    }
    fp = fopen(FILE_ADMIN_PASSWORD, "w");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "%s\n", password);
    fclose(fp);
    return 1;
}

/* 学生密码独立存放在 student_passwords.csv；未记录的学生使用默认初始密码 */
int storage_loadStudentPassword(const char *studentId, char *outPassword, int bufSize)
{
    FILE *fp;
    char line[256];

    if (studentId == NULL || studentId[0] == '\0' || outPassword == NULL || bufSize <= 0) {
        return 0;
    }
    fp = fopen(FILE_STUDENT_PASSWORDS, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[8];
        int n;

        storage_stripBom(line);
        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        n = utils_splitCsv(line, fields, MAX_NAME_LEN + 8, 8);
        if (n < 2) {
            continue;
        }
        utils_trim(fields[0]);
        utils_trim(fields[1]);
        if (strcmp(fields[0], "学号") == 0) {
            continue; /* 跳过表头 */
        }
        if (strcmp(fields[0], studentId) == 0 && fields[1][0] != '\0') {
            snprintf(outPassword, bufSize, "%s", fields[1]);
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int storage_saveStudentPassword(const char *studentId, const char *password)
{
    typedef struct {
        char id[MAX_ID_LEN];
        char password[MAX_PASSWORD_LEN];
    } PwdEntry;

    FILE *fp;
    char line[256];
    PwdEntry *entries = NULL;
    int count = 0;
    int capacity = 0;
    int found = -1;
    int i;

    if (studentId == NULL || studentId[0] == '\0' ||
        password == NULL || password[0] == '\0') {
        return 0;
    }

    fp = fopen(FILE_STUDENT_PASSWORDS, "r");
    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp) != NULL) {
            char *fields[8];
            int n;

            storage_stripBom(line);
            utils_trim(line);
            if (line[0] == '\0' || line[0] == '#') {
                continue;
            }
            n = utils_splitCsv(line, fields, MAX_NAME_LEN + 8, 8);
            if (n < 2) {
                continue;
            }
            utils_trim(fields[0]);
            utils_trim(fields[1]);
            if (strcmp(fields[0], "学号") == 0 || fields[0][0] == '\0') {
                continue; /* 跳过表头与无效行 */
            }
            if (count >= capacity) {
                int newCap = (capacity == 0) ? 16 : capacity * 2;
                PwdEntry *grown = (PwdEntry *)realloc(entries, (size_t)newCap * sizeof(PwdEntry));
                if (grown == NULL) {
                    free(entries);
                    fclose(fp);
                    return 0;
                }
                entries = grown;
                capacity = newCap;
            }
            snprintf(entries[count].id, sizeof(entries[count].id), "%s", fields[0]);
            snprintf(entries[count].password, sizeof(entries[count].password), "%s", fields[1]);
            ++count;
        }
        fclose(fp);
    }

    for (i = 0; i < count; ++i) {
        if (strcmp(entries[i].id, studentId) == 0) {
            found = i;
            break;
        }
    }
    if (found >= 0) {
        snprintf(entries[found].password, sizeof(entries[found].password), "%s", password);
    } else {
        if (count >= capacity) {
            int newCap = (capacity == 0) ? 16 : capacity * 2;
            PwdEntry *grown = (PwdEntry *)realloc(entries, (size_t)newCap * sizeof(PwdEntry));
            if (grown == NULL) {
                free(entries);
                return 0;
            }
            entries = grown;
            capacity = newCap;
        }
        snprintf(entries[count].id, sizeof(entries[count].id), "%s", studentId);
        snprintf(entries[count].password, sizeof(entries[count].password), "%s", password);
        ++count;
    }

    fp = fopen(FILE_STUDENT_PASSWORDS, "w");
    if (fp == NULL) {
        free(entries);
        return 0;
    }
    storage_writeBom(fp);
    fprintf(fp, "学号,密码\n");
    for (i = 0; i < count; ++i) {
        fprintf(fp, "%s,%s\n", entries[i].id, entries[i].password);
    }
    fclose(fp);
    free(entries);
    return 1;
}

int storage_loadStudents(const char *path, StudentList *list)
{
    FILE *fp;
    char line[256];

    if (path == NULL || list == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[8];
        int n;

        storage_stripBom(line);
        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        n = utils_splitCsv(line, fields, MAX_NAME_LEN + 8, 8);
        if (n < 2) {
            continue;
        }
        utils_trim(fields[0]);
        utils_trim(fields[1]);
        if (strcmp(fields[0], "学号") == 0) {
            continue; /* 跳过表头 */
        }
        if (fields[0][0] == '\0' || fields[1][0] == '\0') {
            continue;
        }
        student_add(list, fields[0], fields[1]);
    }
    fclose(fp);
    return 1;
}

int storage_saveStudents(const char *path, const StudentList *list)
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
    fprintf(fp, "学号,姓名\n");
    for (i = 0; i < list->count; ++i) {
        fprintf(fp, "%s,%s\n", list->items[i].id, list->items[i].name);
    }
    fclose(fp);
    return 1;
}

int storage_loadAttendance(const char *path, AttendanceList *list, const StudentList *students)
{
    FILE *fp;
    char line[256];

    if (path == NULL || list == NULL || students == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[8];
        int n;
        int ok;
        AttendanceStatus status;

        storage_stripBom(line);
        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        n = utils_splitCsv(line, fields, MAX_NAME_LEN + 8, 8);
        if (n < 4) {
            continue;
        }
        utils_trim(fields[0]);
        utils_trim(fields[1]);
        utils_trim(fields[2]);
        utils_trim(fields[3]);
        if (strcmp(fields[0], "日期") == 0) {
            continue; /* 跳过表头 */
        }
        if (!utils_validateDate(fields[0])) {
            continue;
        }
        if (!student_exists(students, fields[2])) {
            continue; /* 学生不存在则跳过 */
        }
        status = utils_stringToStatus(fields[3], &ok);
        if (!ok) {
            continue;
        }
        attendance_addRecord(list, fields[0], fields[1], fields[2], status);
    }
    fclose(fp);
    return 1;
}

int storage_saveAttendance(const char *path, const AttendanceList *list)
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
    fprintf(fp, "日期,课次,学号,状态\n");
    for (i = 0; i < list->count; ++i) {
        fprintf(fp, "%s,%s,%s,%s\n",
                list->items[i].date, list->items[i].session,
                list->items[i].studentId, utils_statusToString(list->items[i].status));
    }
    fclose(fp);
    return 1;
}

int storage_backupStudents(const char *path, const StudentList *list)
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
    fprintf(fp, "# 学生信息备份\n");
    fprintf(fp, "学号,姓名\n");
    for (i = 0; i < list->count; ++i) {
        fprintf(fp, "%s,%s\n", list->items[i].id, list->items[i].name);
    }
    fclose(fp);
    return 1;
}

int storage_backupAttendance(const char *path, const AttendanceList *list)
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
    fprintf(fp, "# 考勤记录备份\n");
    fprintf(fp, "日期,课次,学号,状态\n");
    for (i = 0; i < list->count; ++i) {
        fprintf(fp, "%s,%s,%s,%s\n",
                list->items[i].date, list->items[i].session,
                list->items[i].studentId, utils_statusToString(list->items[i].status));
    }
    fclose(fp);
    return 1;
}

int storage_restoreStudentsFromTxt(const char *path, StudentList *list)
{
    FILE *fp;
    char line[256];

    if (path == NULL || list == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[8];
        int n;

        storage_stripBom(line);
        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        n = utils_splitCsv(line, fields, MAX_NAME_LEN + 8, 8);
        if (n < 2) {
            continue;
        }
        utils_trim(fields[0]);
        utils_trim(fields[1]);
        if (strcmp(fields[0], "学号") == 0) {
            continue;
        }
        if (fields[0][0] == '\0' || fields[1][0] == '\0') {
            continue;
        }
        student_add(list, fields[0], fields[1]);
    }
    fclose(fp);
    return 1;
}

int storage_restoreAttendanceFromTxt(const char *path, AttendanceList *list,
                                     const StudentList *students)
{
    FILE *fp;
    char line[256];

    if (path == NULL || list == NULL || students == NULL) {
        return 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *fields[8];
        int n;
        int ok;
        AttendanceStatus status;

        storage_stripBom(line);
        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        n = utils_splitCsv(line, fields, MAX_NAME_LEN + 8, 8);
        if (n < 4) {
            continue;
        }
        utils_trim(fields[0]);
        utils_trim(fields[1]);
        utils_trim(fields[2]);
        utils_trim(fields[3]);
        if (strcmp(fields[0], "日期") == 0) {
            continue;
        }
        if (!utils_validateDate(fields[0])) {
            continue;
        }
        if (!student_exists(students, fields[2])) {
            continue;
        }
        status = utils_stringToStatus(fields[3], &ok);
        if (!ok) {
            continue;
        }
        attendance_addRecord(list, fields[0], fields[1], fields[2], status);
    }
    fclose(fp);
    return 1;
}

int storage_loadAll(StudentList *students, AttendanceList *attendance)
{
    int ok = 1;

    if (students == NULL || attendance == NULL) {
        return 0;
    }
    if (!storage_loadStudents(FILE_STUDENTS, students)) {
        ok = 0;
    }
    if (!storage_loadAttendance(FILE_ATTENDANCE, attendance, students)) {
        ok = 0;
    }
    return ok;
}

int storage_saveAll(const StudentList *students, const AttendanceList *attendance)
{
    int ok = 1;

    if (students == NULL || attendance == NULL) {
        return 0;
    }
    if (!storage_saveStudents(FILE_STUDENTS, students)) {
        ok = 0;
    }
    if (!storage_saveAttendance(FILE_ATTENDANCE, attendance)) {
        ok = 0;
    }
    return ok;
}

int storage_backupAll(const StudentList *students, const AttendanceList *attendance)
{
    int ok = 1;

    if (students == NULL || attendance == NULL) {
        return 0;
    }
    if (!storage_backupStudents(FILE_STUDENTS_BAK, students)) {
        ok = 0;
    }
    if (!storage_backupAttendance(FILE_ATTENDANCE_BAK, attendance)) {
        ok = 0;
    }
    return ok;
}

