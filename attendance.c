/*
 * attendance.c
 * 班级考勤管理系统 —— M04 考勤管理模块（attendance）实现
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
 * M04 考勤管理模块（attendance）实现
 * ============================================================ */

static int attendance_ensureCapacity(AttendanceList *list, int minCapacity)
{
    int newCapacity;
    AttendanceRecord *newItems;

    if (list == NULL) {
        return 0;
    }
    if (list->capacity >= minCapacity) {
        return 1;
    }
    newCapacity = (list->capacity > 0) ? list->capacity * 2 : 8;
    while (newCapacity < minCapacity) {
        newCapacity *= 2;
    }
    newItems = (AttendanceRecord *)realloc(list->items,
                                           (size_t)newCapacity * sizeof(AttendanceRecord));
    if (newItems == NULL) {
        return 0;
    }
    list->items = newItems;
    list->capacity = newCapacity;
    return 1;
}

static const char *attendance_findStudentName(const StudentList *students, const char *studentId)
{
    int i;

    if (students != NULL && studentId != NULL) {
        for (i = 0; i < students->count; ++i) {
            if (strcmp(students->items[i].id, studentId) == 0) {
                return students->items[i].name;
            }
        }
    }
    return studentId;
}

void attendance_initList(AttendanceList *list)
{
    if (list == NULL) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void attendance_freeList(AttendanceList *list)
{
    if (list == NULL) {
        return;
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

AttendanceRecord *attendance_findExact(AttendanceList *list, const char *date,
                                       const char *session, const char *studentId)
{
    int i;

    if (list == NULL || date == NULL || session == NULL || studentId == NULL) {
        return NULL;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].date, date) == 0 &&
            strcmp(list->items[i].session, session) == 0 &&
            strcmp(list->items[i].studentId, studentId) == 0) {
            return &list->items[i];
        }
    }
    return NULL;
}

int attendance_addRecord(AttendanceList *list, const char *date, const char *session,
                         const char *studentId, AttendanceStatus status)
{
    AttendanceRecord *r;

    if (list == NULL || date == NULL || session == NULL || studentId == NULL) {
        return 0;
    }
    if (attendance_findExact(list, date, session, studentId) != NULL) {
        return 0;
    }
    if (!attendance_ensureCapacity(list, list->count + 1)) {
        return 0;
    }
    r = &list->items[list->count];
    snprintf(r->date, MAX_DATE_LEN, "%s", date);
    snprintf(r->session, MAX_SESSION_LEN, "%s", session);
    snprintf(r->studentId, MAX_ID_LEN, "%s", studentId);
    r->status = status;
    ++list->count;
    return 1;
}

int attendance_modifyStatus(AttendanceList *list, const char *date, const char *session,
                            const char *studentId, AttendanceStatus newStatus)
{
    AttendanceRecord *r = attendance_findExact(list, date, session, studentId);

    if (r == NULL) {
        return 0;
    }
    r->status = newStatus;
    return 1;
}

int attendance_deleteRecord(AttendanceList *list, const char *date, const char *session,
                            const char *studentId)
{
    int i;
    int j;

    if (list == NULL || date == NULL || session == NULL || studentId == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].date, date) == 0 &&
            strcmp(list->items[i].session, session) == 0 &&
            strcmp(list->items[i].studentId, studentId) == 0) {
            for (j = i; j < list->count - 1; ++j) {
                list->items[j] = list->items[j + 1];
            }
            --list->count;
            return 1;
        }
    }
    return 0;
}

int attendance_deleteByStudent(AttendanceList *list, const char *studentId)
{
    int i = 0;
    int deleted = 0;

    if (list == NULL || studentId == NULL) {
        return 0;
    }
    while (i < list->count) {
        if (strcmp(list->items[i].studentId, studentId) == 0) {
            int j;
            for (j = i; j < list->count - 1; ++j) {
                list->items[j] = list->items[j + 1];
            }
            --list->count;
            ++deleted;
        } else {
            ++i;
        }
    }
    return deleted;
}

int attendance_queryByStudent(const AttendanceList *list, const char *studentId,
                              AttendanceList *outList)
{
    int i;
    int n = 0;

    if (list == NULL || studentId == NULL || outList == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].studentId, studentId) == 0) {
            if (attendance_addRecord(outList, list->items[i].date, list->items[i].session,
                                     list->items[i].studentId, list->items[i].status)) {
                ++n;
            }
        }
    }
    return n;
}

int attendance_queryByDate(const AttendanceList *list, const char *date,
                           AttendanceList *outList)
{
    int i;
    int n = 0;

    if (list == NULL || date == NULL || outList == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].date, date) == 0) {
            if (attendance_addRecord(outList, list->items[i].date, list->items[i].session,
                                     list->items[i].studentId, list->items[i].status)) {
                ++n;
            }
        }
    }
    return n;
}

int attendance_queryByStatus(const AttendanceList *list, AttendanceStatus status,
                             AttendanceList *outList)
{
    int i;
    int n = 0;

    if (list == NULL || outList == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (list->items[i].status == status) {
            if (attendance_addRecord(outList, list->items[i].date, list->items[i].session,
                                     list->items[i].studentId, list->items[i].status)) {
                ++n;
            }
        }
    }
    return n;
}

void attendance_printOne(const AttendanceRecord *record, const StudentList *students)
{
    if (record == NULL) {
        return;
    }
    printf("%-12s %-10s %-12s %-8s %s\n",
           record->date, record->session, record->studentId,
           attendance_findStudentName(students, record->studentId),
           utils_statusToString(record->status));
}

void attendance_printRecords(const AttendanceList *list, const StudentList *students)
{
    int i;

    if (list == NULL) {
        return;
    }
    if (list->count == 0) {
        printf("暂无考勤记录。\n");
        return;
    }
    printf("%-12s %-10s %-12s %-8s %s\n", "日期", "课次", "学号", "姓名", "状态");
    printf("--------------------------------------------------------\n");
    for (i = 0; i < list->count; ++i) {
        attendance_printOne(&list->items[i], students);
    }
    printf("--------------------------------------------------------\n");
    printf("共 %d 条记录。\n", list->count);
}

int attendance_registerBatch(AttendanceList *list, const StudentList *students,
                             const char *date, const char *session)
{
    int i;
    int count = 0;

    if (list == NULL || students == NULL || date == NULL || session == NULL) {
        return 0;
    }
    if (!utils_validateSession(session)) {
        ui_showError("课次格式错误，应为“第X-Y节”，例如第1-2节。");
        return 0;
    }
    for (i = 0; i < students->count; ++i) {
        AttendanceStatus status;
        int choice;

        printf("学生：%s  %s\n", students->items[i].id, students->items[i].name);
        choice = utils_readIntInRange("请选择状态（1出勤 2迟到 3缺勤 4请假）：", 1, 4);
        utils_validateStatusChoice(choice, &status);
        if (attendance_addRecord(list, date, session, students->items[i].id, status)) {
            ++count;
        }
    }
    return count;
}

