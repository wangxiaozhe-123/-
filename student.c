/*
 * student.c
 * 班级考勤管理系统 —— M03 学生管理模块（student）实现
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
 * M03 学生管理模块（student）实现
 * ============================================================ */

/* 内部函数：确保容量，通常配合 realloc */
static int student_ensureCapacity(StudentList *list, int minCapacity)
{
    int newCapacity;
    Student *newItems;

    if (list == NULL) {
        return 0;
    }
    if (list->capacity >= minCapacity) {
        return 1;
    }
    newCapacity = (list->capacity > 0) ? list->capacity * 2 : 4;
    while (newCapacity < minCapacity) {
        newCapacity *= 2;
    }
    newItems = (Student *)realloc(list->items, (size_t)newCapacity * sizeof(Student));
    if (newItems == NULL) {
        return 0;
    }
    list->items = newItems;
    list->capacity = newCapacity;
    return 1;
}

void student_initList(StudentList *list)
{
    if (list == NULL) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void student_freeList(StudentList *list)
{
    if (list == NULL) {
        return;
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int student_exists(const StudentList *list, const char *id)
{
    int i;

    if (list == NULL || id == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].id, id) == 0) {
            return 1;
        }
    }
    return 0;
}

Student *student_findById(StudentList *list, const char *id)
{
    int i;

    if (list == NULL || id == NULL) {
        return NULL;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].id, id) == 0) {
            return &list->items[i];
        }
    }
    return NULL;
}

int student_findByName(const StudentList *list, const char *name, StudentList *outList)
{
    int i;
    int found = 0;

    if (list == NULL || name == NULL || outList == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strstr(list->items[i].name, name) != NULL) {
            if (student_add(outList, list->items[i].id, list->items[i].name)) {
                ++found;
            }
        }
    }
    return found;
}

int student_add(StudentList *list, const char *id, const char *name)
{
    Student *s;

    if (list == NULL || id == NULL || name == NULL) {
        return 0;
    }
    if (id[0] == '\0' || name[0] == '\0') {
        return 0;
    }
    if (student_exists(list, id)) {
        return 0;
    }
    if (!student_ensureCapacity(list, list->count + 1)) {
        return 0;
    }
    s = &list->items[list->count];
    snprintf(s->id, MAX_ID_LEN, "%s", id);
    snprintf(s->name, MAX_NAME_LEN, "%s", name);
    ++list->count;
    return 1;
}

int student_modifyName(StudentList *list, const char *id, const char *newName)
{
    Student *s;

    if (newName == NULL || newName[0] == '\0') {
        return 0;
    }
    s = student_findById(list, id);
    if (s == NULL) {
        return 0;
    }
    snprintf(s->name, MAX_NAME_LEN, "%s", newName);
    return 1;
}

int student_deleteById(StudentList *list, const char *id)
{
    int i;
    int j;

    if (list == NULL || id == NULL) {
        return 0;
    }
    for (i = 0; i < list->count; ++i) {
        if (strcmp(list->items[i].id, id) == 0) {
            for (j = i; j < list->count - 1; ++j) {
                list->items[j] = list->items[j + 1];
            }
            --list->count;
            return 1;
        }
    }
    return 0;
}

void student_printOne(const Student *student)
{
    if (student == NULL) {
        return;
    }
    printf("%-14s%s\n", student->id, student->name);
}

void student_printAll(const StudentList *list)
{
    int i;

    if (list == NULL) {
        return;
    }
    if (list->count == 0) {
        printf("暂无学生信息。\n");
        return;
    }
    printf("%-14s%s\n", "学号", "姓名");
    printf("----------------------------------------\n");
    for (i = 0; i < list->count; ++i) {
        student_printOne(&list->items[i]);
    }
    printf("----------------------------------------\n");
    printf("共 %d 名学生。\n", list->count);
}

void student_sortById(StudentList *list)
{
    int i;
    int j;
    Student tmp;

    if (list == NULL) {
        return;
    }
    for (i = 0; i < list->count - 1; ++i) {
        for (j = 0; j < list->count - 1 - i; ++j) {
            if (strcmp(list->items[j].id, list->items[j + 1].id) > 0) {
                tmp = list->items[j];
                list->items[j] = list->items[j + 1];
                list->items[j + 1] = tmp;
            }
        }
    }
}

