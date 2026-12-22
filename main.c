/*
 * main.c
 * 班级考勤管理系统 —— M09 主控模块（main）实现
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

/* 主控循环退出标志：学生在学生菜单选择“退出系统”时置 1 */
static int g_exitApp = 0;

/* ============================================================
 * M09 主控模块（main）实现
 * ============================================================ */

static void app_init(StudentList *students, AttendanceList *attendance, Session *session)
{
    student_initList(students);
    attendance_initList(attendance);
    session->role = ROLE_ADMIN;
    session->studentId[0] = '\0';
    session->loggedIn = 0;
    storage_loadAll(students, attendance);
    auth_initAdminPassword();
}

static void app_cleanup(StudentList *students, AttendanceList *attendance)
{
    student_freeList(students);
    attendance_freeList(attendance);
}

static int app_login(Session *session, const StudentList *students)
{
    if (!auth_selectRole(session)) {
        return 0;
    }
    if (!auth_isAdmin(session)) {
        if (!auth_identifyStudent(students, session)) {
            return 0;
        }
    }
    auth_printSession(session);
    return 1;
}

static void app_adminLoop(Session *session, StudentList *students, AttendanceList *attendance)
{
    int choice;

    while (1) {
        utils_clearScreen();
        ui_showTitle(SYS_NAME " v1.0 - 管理员菜单");
        auth_printSession(session);
        ui_showAdminMenu();
        choice = ui_readMenuChoice(1, 9);
        if (choice == 9) {
            ui_showMessage("已退出管理员菜单。");
            break;
        }
        ui_adminDispatch(choice, students, attendance);
    }
}

static void app_studentLoop(Session *session, const StudentList *students,
                            const AttendanceList *attendance)
{
    int choice;

    while (1) {
        utils_clearScreen();
        ui_showTitle(SYS_NAME " v1.0 - 学生菜单");
        ui_showStudentMenu(session);
        choice = ui_readMenuChoice(1, 5);
        if (choice == 4) {
            ui_showMessage("返回身份选择。");
            break;
        }
        if (choice == 5) {
            g_exitApp = 1;
            break;
        }
        ui_studentDispatch(choice, session, attendance, students);
    }
}

static int app_run(void)
{
    StudentList students;
    AttendanceList attendance;
    Session session;

    app_init(&students, &attendance, &session);

    while (!g_exitApp) {
        utils_clearScreen();
        ui_showTitle(SYS_NAME " v1.0");
        if (!app_login(&session, &students)) {
            if (!utils_confirm("登录失败，是否重试？(y/n)：")) {
                break;
            }
            continue;
        }
        if (auth_isAdmin(&session)) {
            app_adminLoop(&session, &students, &attendance);
            break; /* 管理员退出即结束程序 */
        }
        app_studentLoop(&session, &students, &attendance);
        /* 学生选择“返回上级”时继续外层循环重新登录 */
    }

    if (storage_saveAll(&students, &attendance)) {
        printf("数据已保存。\n");
    } else {
        ui_showError("数据保存失败！");
    }
    app_cleanup(&students, &attendance);
    return 0;
}


#ifndef GUI_BUILD
int main(void)
{
#ifdef _WIN32
    /* 将控制台输入/输出代码页切换为 UTF-8，使中文无需手动 chcp 65001 即正常显示 */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    return app_run();
}
#endif /* GUI_BUILD */
