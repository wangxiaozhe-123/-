/*
 * ui.c
 * 班级考勤管理系统 —— M08 控制台界面模块（ui）实现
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
 * M08 控制台界面模块（ui）实现
 * ============================================================ */

void ui_showTitle(const char *title)
{
    printf("\n==========================================\n");
    printf("  %s\n", title != NULL ? title : SYS_NAME);
    printf("==========================================\n");
}

void ui_showIdentityMenu(void)
{
    printf("\n----- 身份选择 -----\n");
    printf("1. 管理员\n");
    printf("2. 普通学生\n");
}

void ui_showAdminMenu(void)
{
    printf("\n----- 管理员菜单 -----\n");
    printf("1. 学生信息管理\n");
    printf("2. 考勤登记\n");
    printf("3. 考勤修改与删除\n");
    printf("4. 考勤查询\n");
    printf("5. 出勤统计\n");
    printf("6. 考勤预警\n");
    printf("7. 数据保存与备份\n");
    printf("8. 修改管理员口令\n");
    printf("9. 退出系统\n");
}

void ui_showStudentMenu(const Session *session)
{
    printf("\n----- 学生菜单 -----\n");
    if (session != NULL) {
        printf("当前学号：%s\n", session->studentId);
    }
    printf("1. 查询本人考勤记录\n");
    printf("2. 查询本人出勤情况\n");
    printf("3. 修改登录密码\n");
    printf("4. 返回上级\n");
    printf("5. 退出系统\n");
}

void ui_showMessage(const char *msg)
{
    printf("[提示] %s\n", msg != NULL ? msg : "");
}

void ui_showError(const char *msg)
{
    printf("[错误] %s\n", msg != NULL ? msg : "");
}

void ui_handleStudentManage(StudentList *students, AttendanceList *attendance)
{
    int choice;

    while (1) {
        printf("\n----- 学生信息管理 -----\n");
        printf("1. 添加学生\n");
        printf("2. 修改学生\n");
        printf("3. 删除学生\n");
        printf("4. 查询学生\n");
        printf("5. 显示所有学生\n");
        printf("6. 按学号排序\n");
        printf("7. 返回上级\n");
        choice = ui_readMenuChoice(1, 7);
        switch (choice) {
            case 1:
                ui_handleAddStudent(students);
                break;
            case 2:
                ui_handleModifyStudent(students);
                break;
            case 3:
                ui_handleDeleteStudent(students, attendance);
                break;
            case 4:
                ui_handleQueryStudent(students);
                break;
            case 5:
                student_printAll(students);
                utils_pause();
                break;
            case 6:
                ui_handleSortStudents(students);
                break;
            case 7:
                return;
            default:
                break;
        }
    }
}

void ui_handleAddStudent(StudentList *students)
{
    char id[MAX_ID_LEN];
    char name[MAX_NAME_LEN];

    if (!utils_readNonEmptyString("请输入学号：", id, sizeof(id))) {
        ui_showError("学号不能为空。");
        utils_pause();
        return;
    }
    if (!utils_readNonEmptyString("请输入姓名：", name, sizeof(name))) {
        ui_showError("姓名不能为空。");
        utils_pause();
        return;
    }
    if (student_add(students, id, name)) {
        ui_showMessage("添加成功！");
    } else {
        ui_showError("添加失败：学号已存在或内存不足。");
    }
    utils_pause();
}

void ui_handleModifyStudent(StudentList *students)
{
    char id[MAX_ID_LEN];
    char newName[MAX_NAME_LEN];

    if (!utils_readNonEmptyString("请输入要修改的学生学号：", id, sizeof(id))) {
        ui_showError("学号不能为空。");
        utils_pause();
        return;
    }
    if (!utils_readNonEmptyString("请输入新的姓名：", newName, sizeof(newName))) {
        ui_showError("姓名不能为空。");
        utils_pause();
        return;
    }
    if (student_modifyName(students, id, newName)) {
        ui_showMessage("修改成功！");
    } else {
        ui_showError("修改失败：未找到该学生。");
    }
    utils_pause();
}

void ui_handleDeleteStudent(StudentList *students, AttendanceList *attendance)
{
    char id[MAX_ID_LEN];
    Student *s;

    if (!utils_readNonEmptyString("请输入要删除的学生学号：", id, sizeof(id))) {
        ui_showError("学号不能为空。");
        utils_pause();
        return;
    }
    s = student_findById(students, id);
    if (s == NULL) {
        ui_showError("未找到该学生。");
        utils_pause();
        return;
    }
    printf("学生信息：%s  %s\n", s->id, s->name);
    if (!utils_confirm("确认删除该学生及其全部考勤记录？(y/n)：")) {
        ui_showMessage("已取消删除。");
        utils_pause();
        return;
    }
    attendance_deleteByStudent(attendance, id); /* 级联删除考勤 */
    if (student_deleteById(students, id)) {
        ui_showMessage("删除成功！");
    } else {
        ui_showError("删除失败。");
    }
    utils_pause();
}

void ui_handleQueryStudent(const StudentList *students)
{
    int choice;
    char keyword[MAX_NAME_LEN];
    Student *s;
    StudentList out;
    int n;

    printf("\n----- 查询学生 -----\n");
    printf("1. 按学号查询\n");
    printf("2. 按姓名查询\n");
    choice = ui_readMenuChoice(1, 2);
    if (choice == 1) {
        utils_readString("请输入学号：", keyword, sizeof(keyword));
        utils_trim(keyword);
        s = student_findById((StudentList *)students, keyword);
        if (s == NULL) {
            ui_showError("未找到该学生。");
        } else {
            printf("----- 查询结果 -----\n");
            student_printOne(s);
        }
    } else {
        utils_readString("请输入姓名关键字：", keyword, sizeof(keyword));
        utils_trim(keyword);
        student_initList(&out);
        n = student_findByName(students, keyword, &out);
        if (n == 0) {
            ui_showError("未找到匹配的学生。");
        } else {
            printf("----- 查询到 %d 名学生 -----\n", n);
            student_printAll(&out);
        }
        student_freeList(&out);
    }
    utils_pause();
}

void ui_handleSortStudents(StudentList *students)
{
    student_sortById(students);
    ui_showMessage("已按学号升序排序。");
    student_printAll(students);
    utils_pause();
}

void ui_handleAttendanceRegister(AttendanceList *attendance, const StudentList *students)
{
    char date[MAX_DATE_LEN];
    char session[MAX_SESSION_LEN];
    int n;

    if (students->count == 0) {
        ui_showError("暂无学生，请先添加学生。");
        utils_pause();
        return;
    }
    utils_readString("请输入日期（YYYY-MM-DD）：", date, sizeof(date));
    utils_trim(date);
    if (!utils_validateDate(date)) {
        ui_showError("日期格式错误，应为 YYYY-MM-DD。");
        utils_pause();
        return;
    }
    utils_readString("请输入课次（如第1-2节）：", session, sizeof(session));
    utils_trim(session);
    n = attendance_registerBatch(attendance, students, date, session);
    printf("成功登记 %d 条考勤记录。\n", n);
    utils_pause();
}

void ui_handleAttendanceModify(AttendanceList *attendance, const StudentList *students)
{
    (void)students;
    char date[MAX_DATE_LEN];
    char session[MAX_SESSION_LEN];
    char id[MAX_ID_LEN];
    AttendanceRecord *r;
    AttendanceStatus status;
    int choice;

    utils_readString("请输入日期（YYYY-MM-DD）：", date, sizeof(date));
    utils_trim(date);
    utils_readString("请输入课次（如第1-2节）：", session, sizeof(session));
    utils_trim(session);
    utils_readString("请输入学号：", id, sizeof(id));
    utils_trim(id);
    r = attendance_findExact(attendance, date, session, id);
    if (r == NULL) {
        ui_showError("未找到对应的考勤记录。");
        utils_pause();
        return;
    }
    printf("原记录：%s %s %s %s\n", r->date, r->session, r->studentId,
           utils_statusToString(r->status));
    choice = utils_readIntInRange("请输入新状态（1出勤 2迟到 3缺勤 4请假）：", 1, 4);
    utils_validateStatusChoice(choice, &status);
    if (!utils_confirm("确认修改该记录？(y/n)：")) {
        ui_showMessage("已取消修改。");
        utils_pause();
        return;
    }
    if (attendance_modifyStatus(attendance, date, session, id, status)) {
        ui_showMessage("修改成功！");
    } else {
        ui_showError("修改失败。");
    }
    utils_pause();
}

void ui_handleAttendanceDelete(AttendanceList *attendance, const StudentList *students)
{
    char date[MAX_DATE_LEN];
    char session[MAX_SESSION_LEN];
    char id[MAX_ID_LEN];
    AttendanceRecord *r;

    (void)students;
    utils_readString("请输入日期（YYYY-MM-DD）：", date, sizeof(date));
    utils_trim(date);
    utils_readString("请输入课次（如第1-2节）：", session, sizeof(session));
    utils_trim(session);
    utils_readString("请输入学号：", id, sizeof(id));
    utils_trim(id);
    r = attendance_findExact(attendance, date, session, id);
    if (r == NULL) {
        ui_showError("未找到对应的考勤记录。");
        utils_pause();
        return;
    }
    printf("待删记录：%s %s %s %s\n", r->date, r->session, r->studentId,
           utils_statusToString(r->status));
    if (!utils_confirm("确认删除该记录？(y/n)：")) {
        ui_showMessage("已取消删除。");
        utils_pause();
        return;
    }
    if (attendance_deleteRecord(attendance, date, session, id)) {
        ui_showMessage("删除成功！");
    } else {
        ui_showError("删除失败。");
    }
    utils_pause();
}

void ui_handleAttendanceQuery(const AttendanceList *attendance, const StudentList *students)
{
    int choice;
    int n = 0;
    char buf[MAX_ID_LEN];
    AttendanceList out;
    AttendanceStatus status;

    printf("\n----- 考勤查询 -----\n");
    printf("1. 按学生查询\n");
    printf("2. 按日期查询\n");
    printf("3. 按状态查询\n");
    choice = ui_readMenuChoice(1, 3);

    attendance_initList(&out);
    switch (choice) {
        case 1:
            utils_readString("请输入学号：", buf, sizeof(buf));
            utils_trim(buf);
            n = attendance_queryByStudent(attendance, buf, &out);
            break;
        case 2:
            utils_readString("请输入日期（YYYY-MM-DD）：", buf, sizeof(buf));
            utils_trim(buf);
            n = attendance_queryByDate(attendance, buf, &out);
            break;
        case 3: {
            int c = utils_readIntInRange("请输入状态（1出勤 2迟到 3缺勤 4请假）：", 1, 4);
            utils_validateStatusChoice(c, &status);
            n = attendance_queryByStatus(attendance, status, &out);
            break;
        }
        default:
            break;
    }
    if (n == 0) {
        ui_showError("未找到匹配的考勤记录。");
    } else {
        attendance_printRecords(&out, students);
    }
    attendance_freeList(&out);
    utils_pause();
}

void ui_handleStats(const StudentList *students, const AttendanceList *attendance)
{
    int choice;
    char buf[MAX_ID_LEN];
    Student *s;
    StudentStat st;
    ClassStat cs;

    printf("\n----- 出勤统计 -----\n");
    printf("1. 个人出勤统计\n");
    printf("2. 班级统计（指定日期）\n");
    printf("3. 班级统计（全部记录）\n");
    printf("4. 返回上级\n");
    choice = ui_readMenuChoice(1, 4);

    switch (choice) {
        case 1:
            utils_readString("请输入学号：", buf, sizeof(buf));
            utils_trim(buf);
            s = student_findById((StudentList *)students, buf);
            if (s == NULL) {
                ui_showError("未找到该学生。");
                break;
            }
            if (stats_calcStudent(attendance, buf, &st)) {
                stats_printStudent(s, &st);
            } else {
                ui_showError("该学生暂无考勤记录。");
            }
            break;
        case 2:
            utils_readString("请输入日期（YYYY-MM-DD）：", buf, sizeof(buf));
            utils_trim(buf);
            if (!utils_validateDate(buf)) {
                ui_showError("日期格式错误。");
                break;
            }
            if (stats_calcClassByDate(attendance, buf, &cs)) {
                stats_printClass(&cs, "班级出勤统计（指定日期）");
            } else {
                ui_showError("该日期暂无考勤记录。");
            }
            break;
        case 3:
            if (stats_calcClassAll(attendance, &cs)) {
                stats_printClass(&cs, "班级出勤统计（全部记录）");
            } else {
                ui_showError("暂无考勤记录。");
            }
            break;
        case 4:
            return;
        default:
            break;
    }
    utils_pause();
}

void ui_handleWarning(const StudentList *students, const AttendanceList *attendance)
{
    WarningItem items[100];
    int n;

    n = stats_getWarningList(students, attendance, items, 100);
    stats_printWarnings(items, n);
    utils_pause();
}

void ui_handleDataIO(const StudentList *students, const AttendanceList *attendance)
{
    int choice;

    printf("\n----- 数据保存与备份 -----\n");
    printf("1. 保存数据（CSV）\n");
    printf("2. 备份数据（TXT）\n");
    printf("3. 从 TXT 备份恢复\n");
    printf("4. 返回上级\n");
    choice = ui_readMenuChoice(1, 4);

    switch (choice) {
        case 1:
            if (storage_saveAll(students, attendance)) {
                ui_showMessage("数据已保存到 CSV 文件。");
            } else {
                ui_showError("保存失败。");
            }
            break;
        case 2:
            if (storage_backupAll(students, attendance)) {
                ui_showMessage("数据已备份为 TXT 文件。");
            } else {
                ui_showError("备份失败。");
            }
            break;
        case 3:
            if (!utils_confirm("恢复将覆盖当前数据，确认继续？(y/n)：")) {
                ui_showMessage("已取消恢复。");
                break;
            }
            student_freeList((StudentList *)students);
            student_initList((StudentList *)students);
            attendance_freeList((AttendanceList *)attendance);
            attendance_initList((AttendanceList *)attendance);
            if (storage_restoreStudentsFromTxt(FILE_STUDENTS_BAK, (StudentList *)students) &&
                storage_restoreAttendanceFromTxt(FILE_ATTENDANCE_BAK,
                                                 (AttendanceList *)attendance, students)) {
                ui_showMessage("已从 TXT 备份恢复数据。");
            } else {
                ui_showError("恢复失败，备份文件可能不存在。");
            }
            break;
        case 4:
            return;
        default:
            break;
    }
    utils_pause();
}

void ui_handleChangeAdminPassword(void)
{
    auth_changeAdminPassword();
    utils_pause();
}

void ui_handleStudentSelfQuery(const Session *session, const AttendanceList *attendance,
                               const StudentList *students)
{
    AttendanceList out;
    int n;

    if (session == NULL) {
        return;
    }
    attendance_initList(&out);
    n = attendance_queryByStudent(attendance, session->studentId, &out);
    if (n == 0) {
        ui_showError("您暂无考勤记录。");
    } else {
        attendance_printRecords(&out, students);
    }
    attendance_freeList(&out);
    utils_pause();
}

void ui_handleStudentSelfStats(const Session *session, const AttendanceList *attendance,
                               const StudentList *students)
{
    Student *s;
    StudentStat st;

    if (session == NULL) {
        return;
    }
    s = student_findById((StudentList *)students, session->studentId);
    if (s == NULL) {
        ui_showError("未找到该学生。");
        utils_pause();
        return;
    }
    if (stats_calcStudent(attendance, session->studentId, &st)) {
        stats_printStudent(s, &st);
    } else {
        ui_showError("您暂无考勤记录。");
    }
    utils_pause();
}

void ui_adminDispatch(int choice, StudentList *students, AttendanceList *attendance)
{
    switch (choice) {
        case 1:
            ui_handleStudentManage(students, attendance);
            break;
        case 2:
            ui_handleAttendanceRegister(attendance, students);
            break;
        case 3: {
            int c;
            printf("\n----- 考勤修改与删除 -----\n");
            printf("1. 修改考勤\n");
            printf("2. 删除考勤\n");
            printf("3. 返回上级\n");
            c = ui_readMenuChoice(1, 3);
            if (c == 1) {
                ui_handleAttendanceModify(attendance, students);
            } else if (c == 2) {
                ui_handleAttendanceDelete(attendance, students);
            }
            break;
        }
        case 4:
            ui_handleAttendanceQuery(attendance, students);
            break;
        case 5:
            ui_handleStats(students, attendance);
            break;
        case 6:
            ui_handleWarning(students, attendance);
            break;
        case 7:
            ui_handleDataIO(students, attendance);
            break;
        case 8:
            ui_handleChangeAdminPassword();
            break;
        case 9:
            break; /* 由 app_adminLoop 处理退出 */
        default:
            break;
    }
}

void ui_studentDispatch(int choice, const Session *session,
                        const AttendanceList *attendance, const StudentList *students)
{
    switch (choice) {
        case 1:
            ui_handleStudentSelfQuery(session, attendance, students);
            break;
        case 2:
            ui_handleStudentSelfStats(session, attendance, students);
            break;
        case 3:
            auth_changeStudentPasswordConsole(session, students);
            break;
        default:
            break; /* 4 返回、5 退出由 app_studentLoop 处理 */
    }
}

int ui_readMenuChoice(int min, int max)
{
    return utils_readIntInRange("请选择操作：", min, max);
}

