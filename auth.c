/*
 * auth.c
 * 班级考勤管理系统 —— M07 身份识别模块（auth）实现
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

/* 启动时由 auth_initAdminPassword 从文件加载；文件不存在则写入默认口令 */
static char g_adminPassword[MAX_PASSWORD_LEN];

/* ============================================================
 * M07 身份识别模块（auth）实现
 * ============================================================ */

void auth_initAdminPassword(void)
{
    char pwd[MAX_PASSWORD_LEN];

    if (storage_loadAdminPassword(pwd, sizeof(pwd))) {
        snprintf(g_adminPassword, MAX_PASSWORD_LEN, "%s", pwd);
    } else {
        snprintf(g_adminPassword, MAX_PASSWORD_LEN, "%s", DEFAULT_ADMIN_PASSWORD);
        storage_saveAdminPassword(g_adminPassword);
    }
}

int auth_selectRole(Session *session)
{
    int choice;

    if (session == NULL) {
        return 0;
    }
    session->loggedIn = 0;
    session->studentId[0] = '\0';

    ui_showIdentityMenu();
    choice = ui_readMenuChoice(1, 2);
    if (choice == 1) {
        session->role = ROLE_ADMIN;
        if (auth_loginAdmin()) {
            session->loggedIn = 1;
            return 1;
        }
        return 0;
    }
    session->role = ROLE_STUDENT;
    return 1; /* 学生还需在 app_login 中通过学号识别 */
}

int auth_verifyAdminPassword(const char *input)
{
    if (input == NULL) {
        return 0;
    }
    return strcmp(input, g_adminPassword) == 0;
}

int auth_verifyAdminAccount(const char *username, const char *password)
{
    if (username == NULL || password == NULL) {
        return 0;
    }
    return strcmp(username, DEFAULT_ADMIN_USERNAME) == 0 &&
           auth_verifyAdminPassword(password);
}

int auth_verifyStudentAccount(const StudentList *students, const char *studentId,
                              const char *password)
{
    char savedPwd[MAX_PASSWORD_LEN];
    const char *expected;

    if (students == NULL || studentId == NULL || password == NULL ||
        !student_exists(students, studentId)) {
        return 0;
    }
    if (storage_loadStudentPassword(studentId, savedPwd, sizeof(savedPwd))) {
        expected = savedPwd;
    } else {
        expected = DEFAULT_STUDENT_PASSWORD;
    }
    return strcmp(password, expected) == 0;
}

int auth_changeStudentPassword(const StudentList *students, const char *studentId,
                               const char *oldPassword, const char *newPassword,
                               const char *confirmPassword)
{
    char savedPwd[MAX_PASSWORD_LEN];
    const char *expected;

    if (students == NULL || studentId == NULL || oldPassword == NULL ||
        newPassword == NULL || confirmPassword == NULL ||
        !student_exists(students, studentId)) {
        return 0;
    }
    if (storage_loadStudentPassword(studentId, savedPwd, sizeof(savedPwd))) {
        expected = savedPwd;
    } else {
        expected = DEFAULT_STUDENT_PASSWORD;
    }
    if (strcmp(oldPassword, expected) != 0) {
        return 0;
    }
    if (newPassword[0] == '\0' || strcmp(newPassword, confirmPassword) != 0) {
        return 0;
    }
    return storage_saveStudentPassword(studentId, newPassword);
}

int auth_loginAdmin(void)
{
    char username[MAX_ID_LEN];
    char password[MAX_PASSWORD_LEN];
    int attempt = 0;

    while (attempt < 3) {
        utils_readString("请输入管理员用户名：", username, sizeof(username));
        utils_trim(username);
        utils_readString("请输入管理员密码：", password, sizeof(password));
        utils_trim(password);
        if (auth_verifyAdminAccount(username, password)) {
            ui_showMessage("用户名和密码正确，登录成功！");
            return 1;
        }
        ++attempt;
        printf("用户名或密码错误！剩余尝试次数：%d\n", 3 - attempt);
    }
    ui_showError("用户名或密码错误次数过多，登录失败。");
    return 0;
}

int auth_changeAdminPassword(void)
{
    char oldPwd[MAX_PASSWORD_LEN];
    char newPwd1[MAX_PASSWORD_LEN];
    char newPwd2[MAX_PASSWORD_LEN];

    utils_readString("请输入原口令：", oldPwd, sizeof(oldPwd));
    utils_trim(oldPwd);
    if (!auth_verifyAdminPassword(oldPwd)) {
        ui_showError("原口令错误，修改失败。");
        return 0;
    }
    utils_readString("请输入新口令：", newPwd1, sizeof(newPwd1));
    utils_trim(newPwd1);
    if (newPwd1[0] == '\0') {
        ui_showError("新口令不能为空，修改失败。");
        return 0;
    }
    utils_readString("请再次输入新口令：", newPwd2, sizeof(newPwd2));
    utils_trim(newPwd2);
    if (strcmp(newPwd1, newPwd2) != 0) {
        ui_showError("两次输入的新口令不一致，修改失败。");
        return 0;
    }
    if (!storage_saveAdminPassword(newPwd1)) {
        ui_showError("口令保存失败。");
        return 0;
    }
    snprintf(g_adminPassword, MAX_PASSWORD_LEN, "%s", newPwd1);
    ui_showMessage("管理员口令修改成功！");
    return 1;
}

int auth_identifyStudent(const StudentList *students, Session *session)
{
    char id[MAX_ID_LEN];
    char password[MAX_PASSWORD_LEN];
    int i;

    if (students == NULL || session == NULL) {
        return 0;
    }
    utils_readString("请输入学号（用户名）：", id, sizeof(id));
    utils_trim(id);
    utils_readString("请输入密码：", password, sizeof(password));
    utils_trim(password);
    if (!student_exists(students, id)) {
        ui_showError("未找到该学号，登录失败。");
        return 0;
    }
    if (!auth_verifyStudentAccount(students, id, password)) {
        ui_showError("密码错误，登录失败。");
        return 0;
    }
    session->role = ROLE_STUDENT;
    snprintf(session->studentId, MAX_ID_LEN, "%s", id);
    session->loggedIn = 1;
    for (i = 0; i < students->count; ++i) {
        if (strcmp(students->items[i].id, id) == 0) {
            printf("学号和密码验证成功，欢迎 %s！\n", students->items[i].name);
            break;
        }
    }
    return 1;
}

int auth_changeStudentPasswordConsole(const Session *session, const StudentList *students)
{
    char oldPwd[MAX_PASSWORD_LEN];
    char newPwd1[MAX_PASSWORD_LEN];
    char newPwd2[MAX_PASSWORD_LEN];

    if (session == NULL || !session->loggedIn || session->role != ROLE_STUDENT ||
        students == NULL) {
        ui_showError("当前不是学生登录状态，无法修改密码。");
        return 0;
    }
    utils_readString("请输入原密码：", oldPwd, sizeof(oldPwd));
    utils_trim(oldPwd);
    utils_readString("请输入新密码：", newPwd1, sizeof(newPwd1));
    utils_trim(newPwd1);
    utils_readString("请再次输入新密码：", newPwd2, sizeof(newPwd2));
    utils_trim(newPwd2);
    if (auth_changeStudentPassword(students, session->studentId,
                                   oldPwd, newPwd1, newPwd2)) {
        ui_showMessage("登录密码修改成功！");
        return 1;
    }
    ui_showError("修改失败：请检查原密码、新密码是否为空以及两次输入是否一致。");
    return 0;
}

int auth_isAdmin(const Session *session)
{
    return session != NULL && session->loggedIn && session->role == ROLE_ADMIN;
}

void auth_printSession(const Session *session)
{
    if (session == NULL) {
        return;
    }
    if (session->role == ROLE_ADMIN) {
        printf("当前身份：管理员\n");
    } else if (session->role == ROLE_STUDENT) {
        printf("当前身份：学生  学号：%s\n", session->studentId);
    } else {
        printf("当前身份：未登录\n");
    }
}

