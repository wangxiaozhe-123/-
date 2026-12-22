/*
 * stats.c
 * 班级考勤管理系统 —— M05 统计预警模块（stats）实现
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
 * M05 统计预警模块（stats）实现
 * ============================================================ */

/* 内部函数：旷课 = 缺勤 + 迟到 + (请假 >= 阈值 ? 请假数 : 0) */
static int stats_computeTruant(int absent, int late, int leave)
{
    int truant = absent + late;

    if (leave >= LEAVE_TRUANT_THRESHOLD) {
        truant += leave;
    }
    return truant;
}

int stats_calcStudent(const AttendanceList *list, const char *studentId, StudentStat *outStat)
{
    int i;

    if (outStat == NULL) {
        return 0;
    }
    memset(outStat, 0, sizeof(*outStat));
    if (list == NULL || studentId == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].studentId, studentId) != 0) {
            continue;
        }
        ++outStat->total;
        switch (list->items[i].status) {
            case ST_PRESENT:
                ++outStat->present;
                break;
            case ST_LATE:
                ++outStat->late;
                break;
            case ST_ABSENT:
                ++outStat->absent;
                break;
            case ST_LEAVE:
                ++outStat->leave;
                break;
            default:
                break;
        }
    }
    if (outStat->total == 0) {
        return 0;
    }
    outStat->truant = stats_computeTruant(outStat->absent, outStat->late, outStat->leave);
    outStat->rate = (double)outStat->present * 100.0 / (double)outStat->total;
    return 1;
}

void stats_printStudent(const Student *student, const StudentStat *stat)
{
    if (stat == NULL) {
        return;
    }
    if (student != NULL) {
        printf("===== %s %s 出勤统计 =====\n", student->id, student->name);
    } else {
        printf("===== 出勤统计 =====\n");
    }
    printf("有记录次数：%d\n", stat->total);
    printf("出勤：%d   迟到：%d   缺勤：%d   请假：%d\n",
           stat->present, stat->late, stat->absent, stat->leave);
    printf("旷课次数：%d\n", stat->truant);
    printf("出勤率：%.2f%%\n", stat->rate);
}

int stats_calcClassByDate(const AttendanceList *list, const char *date, ClassStat *outStat)
{
    int i;

    if (outStat == NULL) {
        return 0;
    }
    memset(outStat, 0, sizeof(*outStat));
    if (list == NULL || date == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].date, date) != 0) {
            continue;
        }
        ++outStat->totalRecords;
        switch (list->items[i].status) {
            case ST_PRESENT:
                ++outStat->present;
                break;
            case ST_LATE:
                ++outStat->late;
                break;
            case ST_ABSENT:
                ++outStat->absent;
                break;
            case ST_LEAVE:
                ++outStat->leave;
                break;
            default:
                break;
        }
    }
    if (outStat->totalRecords == 0) {
        return 0;
    }
    outStat->truant = stats_computeTruant(outStat->absent, outStat->late, outStat->leave);
    outStat->rate = (double)outStat->present * 100.0 / (double)outStat->totalRecords;
    return 1;
}

int stats_calcClassAll(const AttendanceList *list, ClassStat *outStat)
{
    int i;

    if (outStat == NULL) {
        return 0;
    }
    memset(outStat, 0, sizeof(*outStat));
    if (list == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        ++outStat->totalRecords;
        switch (list->items[i].status) {
            case ST_PRESENT:
                ++outStat->present;
                break;
            case ST_LATE:
                ++outStat->late;
                break;
            case ST_ABSENT:
                ++outStat->absent;
                break;
            case ST_LEAVE:
                ++outStat->leave;
                break;
            default:
                break;
        }
    }
    if (outStat->totalRecords == 0) {
        return 0;
    }
    outStat->truant = stats_computeTruant(outStat->absent, outStat->late, outStat->leave);
    outStat->rate = (double)outStat->present * 100.0 / (double)outStat->totalRecords;
    return 1;
}

void stats_printClass(const ClassStat *stat, const char *title)
{
    if (stat == NULL) {
        return;
    }
    printf("===== %s =====\n", title != NULL ? title : "班级出勤统计");
    printf("记录总数：%d\n", stat->totalRecords);
    printf("出勤：%d   迟到：%d   缺勤：%d   请假：%d\n",
           stat->present, stat->late, stat->absent, stat->leave);
    printf("旷课次数合计：%d\n", stat->truant);
    printf("出勤率：%.2f%%\n", stat->rate);
}

int stats_countTruantByStudent(const AttendanceList *list, const char *studentId)
{
    StudentStat stat;

    if (!stats_calcStudent(list, studentId, &stat)) {
        return 0;
    }
    return stat.truant;
}

int stats_getWarningList(const StudentList *students, const AttendanceList *list,
                         WarningItem *outItems, int maxItems)
{
    int i;
    int count = 0;

    if (students == NULL || list == NULL || outItems == NULL || maxItems <= 0) {
        return 0;
    }
    for (i = 0; i < students->count && count < maxItems; ++i) {
        int truant = stats_countTruantByStudent(list, students->items[i].id);

        if (truant > WARN_THRESHOLD) {
            snprintf(outItems[count].studentId, MAX_ID_LEN, "%s", students->items[i].id);
            snprintf(outItems[count].name, MAX_NAME_LEN, "%s", students->items[i].name);
            outItems[count].truantCount = truant;
            ++count;
        }
    }
    return count;
}

void stats_printWarnings(const WarningItem *items, int count)
{
    int i;

    printf("========== 考勤预警 ==========\n");
    if (items == NULL || count <= 0) {
        printf("暂无旷课超标学生。\n");
        return;
    }
    for (i = 0; i < count; ++i) {
        printf("【预警】学号：%s  姓名：%s  旷课次数：%d  提示：旷课次数超标\n",
               items[i].studentId, items[i].name, items[i].truantCount);
    }
}

