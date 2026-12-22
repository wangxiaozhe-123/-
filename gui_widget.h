/*
 * gui_widget.h
 * 班级考勤管理系统 GUI 版 —— 自绘控件头文件
 *
 * 职责：Button/TextBox/ComboBox/TableView 四个结构定义与 widget_* 函数声明
 * 依赖：gui_app.h（事件结构、AppContext、PageId、gui_textOut）
 * 对应 gui_design.md 第 5.4 节与第 6.2 节
 *
 * 约定：控件只负责输入输出与命中检测，不做任何业务校验
 */

#ifndef GUI_WIDGET_H
#define GUI_WIDGET_H

#include "gui_app.h"

/* ============================================================
 * 5.4 自绘控件结构
 * ============================================================ */

typedef struct {
    int x, y, w, h;
    const char *label;
    int hovered, pressed;
    int primary;                 /* 1=主操作蓝色实心按钮 */
} Button;

typedef struct {
    int x, y, w, h;
    char text[MAX_PASSWORD_LEN];
    int maxLen, cursorPos, active;
    int password;                /* 1=口令框，显示 * 而不是明文 */
    int gbkLead;                 /* ANSI WM_CHAR 的 GBK 前导字节暂存 */
    const char *hint;            /* 占位提示文字 */
} TextBox;

typedef struct {
    int x, y, w, h;
    const char *items[12];       /* 最多 12 个选项 */
    int itemCount, selected, expanded;
} ComboBox;

typedef struct {
    int x, y, w, h;
    const char *headers[6];      /* 列标题 */
    int colWidths[6];
    int colCount;
    int rowHeight;
    int scroll;                  /* 当前首行索引（滚轮滚动） */
} TableView;

/* ============================================================
 * 6.2 widget_* 函数声明（按依赖顺序）
 * ============================================================ */

/* 通用命中检测 */
int widget_hitRect(int x, int y, int w, int h, int mx, int my);

/* 按钮 */
void widget_buttonInit(Button *btn, int x, int y, int w, int h, const char *label);
int  widget_button(Button *btn, GuiMouseEvent me);

/* 输入框 */
void widget_textBoxInit(TextBox *tb, int x, int y, int w, int h, int maxLen, const char *hint);
void widget_textBoxDraw(TextBox *tb);
int  widget_textBoxInput(TextBox *tb, GuiKeyEvent ke);
void widget_textBoxClear(TextBox *tb);

/* 下拉框 */
void        widget_comboBoxInit(ComboBox *cb, int x, int y, int w, int h,
                                const char *items[], int n, int selected);
int         widget_comboBox(ComboBox *cb, GuiMouseEvent me);
void        widget_comboBoxDrawOverlays(void); /* 每帧末把展开的下拉列表置顶重绘 */
const char *widget_comboBoxText(const ComboBox *cb);

/* 表格 */
void widget_tableInit(TableView *tv, int x, int y, int w, int h,
                      const char *headers[], int colWidths[], int n);
void widget_tableDraw(TableView *tv, char *rows[][6], int rowCount, int selectedRow);
int  widget_tableHitRow(TableView *tv, GuiMouseEvent me);
int  widget_tableScroll(TableView *tv, GuiMouseEvent me, int rowCount);

/* 装饰与导航 */
void widget_panel(int x, int y, int w, int h, const char *title);
void widget_label(int x, int y, const char *utf8, int color);
void widget_navBar(AppContext *ctx, const char *labels[], PageId pages[], int n);

#endif /* GUI_WIDGET_H */
