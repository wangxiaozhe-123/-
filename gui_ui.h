/*
 * gui_ui.h
 * 班级考勤管理系统 GUI 版 —— 高清缩放层与视觉主题
 *
 * 约定：页面与控件继续使用 1000x640 逻辑坐标，所有绘图经本头文件的宏
 * 按 GUI_SCALE(2.0) 放大到 2000x1280 物理像素；鼠标坐标在消息循环反缩放。
 */

#ifndef GUI_UI_H
#define GUI_UI_H

#include <graphics.h>
#include "gui_app.h"

static inline int uiS(int v)
{
    return (int)(v * GUI_SCALE + 0.5);
}

/* 坐标换算：逻辑坐标 -> 居中后的物理像素 */
static inline int uiX(int v)
{
    return (int)(v * GUI_SCALE + 0.5) + g_viewportX;
}

static inline int uiY(int v)
{
    return (int)(v * GUI_SCALE + 0.5) + g_viewportY;
}

/* 颜色线性混合（输入与输出均为 easyX 的 0x00BBGGRR 格式） */
static inline int ui_mix(int c1, int c2, double t)
{
    int b1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, r1 = c1 & 0xFF;
    int b2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, r2 = c2 & 0xFF;
    int b = (int)(b1 + (b2 - b1) * t + 0.5);
    int g = (int)(g1 + (g2 - g1) * t + 0.5);
    int r = (int)(r1 + (r2 - r1) * t + 0.5);
    return (b << 16) | (g << 8) | r;
}

/* 统一坐标/字号缩放，避免改动既有页面布局代码 */
#define fillrectangle(l,t,r,b)        fillrectangle(uiX(l),uiY(t),uiX(r),uiY(b))
#define solidrectangle(l,t,r,b)       solidrectangle(uiX(l),uiY(t),uiX(r),uiY(b))
#define rectangle(l,t,r,b)            rectangle(uiX(l),uiY(t),uiX(r),uiY(b))
#define fillroundrect(l,t,r,b,ew,eh)  fillroundrect(uiX(l),uiY(t),uiX(r),uiY(b),uiS(ew),uiS(eh))
#define solidroundrect(l,t,r,b,ew,eh) solidroundrect(uiX(l),uiY(t),uiX(r),uiY(b),uiS(ew),uiS(eh))
#define roundrect(l,t,r,b,ew,eh)      roundrect(uiX(l),uiY(t),uiX(r),uiY(b),uiS(ew),uiS(eh))
#define line(x1,y1,x2,y2)             line(uiX(x1),uiY(y1),uiX(x2),uiY(y2))
#define fillcircle(x,y,r)             fillcircle(uiX(x),uiY(y),uiS(r))
#define solidcircle(x,y,r)            solidcircle(uiX(x),uiY(y),uiS(r))
#define circle(x,y,r)                 circle(uiX(x),uiY(y),uiS(r))
#define outtextxy(x,y,s)              outtextxy(uiX(x),uiY(y),s)
#define textwidth(s)                  (textwidth(s) / GUI_SCALE)
#define UI_FONT_SCALE   1.45f         /* 全系统字号统一放大 45%，教师端可读性优先 */
#define settextstyle(h,f,font)        settextstyle(uiS((int)((h) * UI_FONT_SCALE)),f,font)

/* 高科技配色（RGB 转 easyX BGR，深空蓝黑 + 霓虹青蓝 + HUD 描边） */
#define UI_RGB(r,g,b)   (((b) << 16) | ((g) << 8) | (r))
#define UI_PRIMARY      UI_RGB(0x00, 0xE5, 0xFF)   /* 霓虹青 */
#define UI_PRIMARY_DARK UI_RGB(0x11, 0x6B, 0xD8)   /* 电光蓝（主按钮底） */
#define UI_PRIMARY_LITE UI_RGB(0x10, 0x32, 0x56)   /* 深蓝高亮面板 */
#define UI_CYAN         UI_RGB(0x38, 0xBD, 0xF8)   /* 数据蓝 */
#define UI_BG           UI_RGB(0x05, 0x0C, 0x1A)   /* 深空底 */
#define UI_BG2          UI_RGB(0x0A, 0x18, 0x30)
#define UI_CARD         UI_RGB(0x0D, 0x1B, 0x33)   /* 深色玻璃面板 */
#define UI_BORDER       UI_RGB(0x1E, 0x4E, 0x7A)   /* 科技细边框 */
#define UI_OUTLINE      UI_RGB(0x00, 0xE5, 0xFF)   /* 霓虹高亮描边 */
#define UI_TEXT         UI_RGB(0xE6, 0xF4, 0xFF)   /* 亮白主文字 */
#define UI_MUTED        UI_RGB(0x8F, 0xA6, 0xC8)
#define UI_SOFT         UI_RGB(0x5B, 0x73, 0x96)
#define UI_SUCCESS      UI_RGB(0x22, 0xE5, 0xA0)
#define UI_SUCCESS_LITE UI_RGB(0x0B, 0x32, 0x30)
#define UI_WARN         UI_RGB(0xFB, 0xBF, 0x24)
#define UI_WARN_LITE    UI_RGB(0x32, 0x26, 0x0B)
#define UI_DANGER       UI_RGB(0xFF, 0x4D, 0x6D)
#define UI_DANGER_LITE  UI_RGB(0x38, 0x12, 0x22)
#define UI_SHADOW       UI_RGB(0x02, 0x06, 0x10)
#define UI_PINK         UI_RGB(0xFF, 0x4D, 0x6D)
#define UI_YELLOW       UI_RGB(0xFB, 0xBF, 0x24)
#define UI_LAVENDER     UI_RGB(0xA7, 0x8B, 0xFA)
#define UI_MINT         UI_RGB(0x22, 0xE5, 0xA0)
#define UI_PEACH        UI_RGB(0x38, 0xBD, 0xF8)

/* 主题绘制原语 */
void ui_initTheme(void);                                   /* 预渲染科技网格背景 */
void ui_drawBackground(void);                              /* 每帧铺背景 */
void ui_card(int x, int y, int w, int h, const char *title);/* 深色玻璃面板 + HUD 角标 */
void ui_appHeader(const char *title, const char *subtitle);/* 科技顶栏 + 核心徽标 */
void ui_sectionTitle(int x, int y, const char *title, int accent); /* 霓虹小标题 */
void ui_toastBar(const char *msg, int isError, int frames);/* 霓虹提示条 */
void ui_techReticle(int cx, int cy, int r, int color);     /* 菱形瞄准光点 */
void ui_techWave(int x, int y, int s, int color);          /* 信号波装饰 */
void ui_techCore(int cx, int cy, double scale, int happy); /* 六边形科技核心 */
void ui_techPanel(int x, int y, int w, int h, int fill, int border); /* 发光描边面板 */

#endif /* GUI_UI_H */
