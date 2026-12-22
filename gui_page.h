/*
 * gui_page.h
 * 班级考勤管理系统 GUI 版 —— 页面分发头文件
 *
 * 职责：声明按 PageId 分发的绘制与事件处理入口
 * 阶段 2：仅提供两个分发函数的骨架，内部显示“GUI 骨架已运行”
 * 依赖：gui_app.h（AppContext / 事件结构）
 */

#ifndef GUI_PAGE_H
#define GUI_PAGE_H

#include "gui_app.h"

/* 统一分发函数：按 ctx->currentPage 调用对应页面的 draw / handle */
void gui_page_dispatchDraw(AppContext *ctx);
void gui_page_dispatchEvent(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 返回登录时清空登录页输入框与焦点 */
void gui_page_resetLogin(void);

/* 登录页 */
void gui_page_drawLogin(AppContext *ctx);
void gui_page_handleLogin(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 管理员主页骨架 */
void gui_page_drawAdminHome(AppContext *ctx);
void gui_page_handleAdminHome(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 学生主页骨架 */
void gui_page_drawStudentHome(AppContext *ctx);
void gui_page_handleStudentHome(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 阶段 6：学生本人考勤与统计（仅当前登录学号数据） */
void gui_page_drawStudentSelf(AppContext *ctx);
void gui_page_handleStudentSelf(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 学生修改登录密码 */
void gui_page_drawStudentPassword(AppContext *ctx);
void gui_page_handleStudentPassword(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 教师补签与状态管理 */
void gui_page_drawSigninAdmin(AppContext *ctx);
void gui_page_handleSigninAdmin(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 学生课堂签到（四种方式，无发布/刷新频率/补签） */
void gui_page_drawStudentSignin(AppContext *ctx);
void gui_page_handleStudentSignin(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 学生扫码签退（仅扫码，不可刷新二维码） */
void gui_page_drawStudentSignout(AppContext *ctx);
void gui_page_handleStudentSignout(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 教师补签退与签退状态管理 */
void gui_page_drawSignoutAdmin(AppContext *ctx);
void gui_page_handleSignoutAdmin(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

/* 阶段 5 管理员功能页 */
void gui_page_drawStudentManage(AppContext *ctx);
void gui_page_handleStudentManage(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

void gui_page_drawAttendance(AppContext *ctx);
void gui_page_handleAttendance(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

void gui_page_drawQuery(AppContext *ctx);
void gui_page_handleQuery(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

void gui_page_drawStats(AppContext *ctx);
void gui_page_handleStats(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

void gui_page_drawWarning(AppContext *ctx);
void gui_page_handleWarning(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

void gui_page_drawDataIo(AppContext *ctx);
void gui_page_handleDataIo(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

void gui_page_drawPassword(AppContext *ctx);
void gui_page_handlePassword(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);

#endif /* GUI_PAGE_H */
