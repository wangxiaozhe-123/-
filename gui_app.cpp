/*
 * gui_app.cpp
 * 班级考勤管理系统 GUI 版 —— 应用骨架实现
 *
 * 职责：程序入口、easyX 窗口、消息循环、AppContext 生命周期、中文输出
 * 阶段 2：只保证窗口能跑、能关、中文不乱码，不实现任何业务功能
 *
 * 入口用普通 main()（保留控制台便于调试），不用 wWinMain
 */

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00   /* Win10：Per-Monitor DPI Awareness v2 */
#endif
#include "gui_app.h"
#include "gui_page.h"
#include "gui_ui.h"       /* 高清缩放层与主题 */

#include <windows.h>      /* SetWindowTextA / MultiByteToWideChar / SetProcessDPIAware */
#include <conio.h>        /* _kbhit / _getch（本阶段未用，保留） */
#include <stdio.h>        /* snprintf */
#include <string.h>       /* memset */
#include <stdlib.h>       /* srand */
#include <time.h>         /* time */

/* 当前窗口句柄（initgraph 返回），供消息循环检测窗口是否被销毁 */
static HWND g_hwnd = NULL;

/* 退出请求标志：由 gui_app_quit() 置位，主循环检测后退出 */
static int g_quitRequested = 0;

/* 当前渲染缩放倍率与内容居中偏移（窗口最大化/缩放时动态更新） */
float g_guiScale = GUI_DEFAULT_SCALE;
int   g_viewportX = 0;
int   g_viewportY = 0;

/* easyX 会把鼠标坐标乘系统 DPI 倍率；再叠加布局缩放才是页面逻辑坐标 */
static double g_inputScale = 1.0;

/* easyX Resize(NULL,w,h) 的画布/客户区边框差（随 DPI 变化，首次 Resize 后实测校正） */
static int g_canvasMarginW = 10;
static int g_canvasMarginH = 10;

/* 客户区尺寸变化时同步画布、背景与缩放倍率 */
static void gui_app_syncViewport(HWND hwnd)
{
    RECT rc;
    int cw, ch;
    float sx, sy;

    if (hwnd == NULL || !GetClientRect(hwnd, &rc)) {
        return;
    }
    cw = rc.right - rc.left;
    ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) {
        return;
    }
    /* 画布尺寸 = 客户区 + 边框补偿；直接传客户区会导致窗口逐帧收缩 */
    if (cw + g_canvasMarginW == getwidth() && ch + g_canvasMarginH == getheight()) {
        return;
    }
    EndBatchDraw();
    Resize(NULL, cw + g_canvasMarginW, ch + g_canvasMarginH);
    /* 实测本次 Resize 后的边框差，适配不同 DPI 缩放 */
    {
        RECT rcAfter;
        if (GetClientRect(hwnd, &rcAfter)) {
            int mw = getwidth() - (rcAfter.right - rcAfter.left);
            int mh = getheight() - (rcAfter.bottom - rcAfter.top);
            if (mw >= 0 && mw <= 64) g_canvasMarginW = mw;
            if (mh >= 0 && mh <= 64) g_canvasMarginH = mh;
        }
    }
    sx = cw / (float)GUI_LOGICAL_W;
    sy = ch / (float)GUI_LOGICAL_H;
    g_guiScale = (sx < sy) ? sx : sy;
    if (g_guiScale < 0.5f) g_guiScale = 0.5f;
    g_viewportX = (int)((cw - GUI_LOGICAL_W * g_guiScale) / 2 + 0.5f);
    g_viewportY = (int)((ch - GUI_LOGICAL_H * g_guiScale) / 2 + 0.5f);
    if (g_viewportX < 0) g_viewportX = 0;
    if (g_viewportY < 0) g_viewportY = 0;
    {
        HDC dc = GetDC(hwnd);
        g_inputScale = (dc ? GetDeviceCaps(dc, LOGPIXELSX) / 96.0 : 1.0) * GUI_SCALE;
        if (dc) ReleaseDC(hwnd, dc);
    }
    ui_initTheme();
    cleardevice();
    BeginBatchDraw();
}

/* ============================================================
 * 中文显示：UTF-8 -> GBK（阶段 1 已验证的解法）
 * ============================================================ */
void gui_utf8ToGbk(const char *src, char *dst, int dstSize)
{
    wchar_t wbuf[1024];
    int wlen;

    if (src == NULL || dst == NULL || dstSize <= 0) {
        return;
    }
    wlen = MultiByteToWideChar(CP_UTF8, 0, src, -1, wbuf, 1024);
    if (wlen <= 0) {
        dst[0] = '\0';
        return;
    }
    WideCharToMultiByte(CP_ACP, 0, wbuf, -1, dst, dstSize, NULL, NULL);
}

void gui_textOut(int x, int y, const char *utf8, int color)
{
    char gbk[512];
    gui_utf8ToGbk(utf8, gbk, sizeof(gbk));
    setcolor(color);
    outtextxy(x, y, gbk);
}

/* ============================================================
 * 事件构造
 * ============================================================ */
GuiMouseEvent gui_app_mouseEvent(int x, int y, int type)
{
    GuiMouseEvent me;
    me.x = x;
    me.y = y;
    me.type = type;
    return me;
}

GuiKeyEvent gui_app_keyEvent(int ch, int key)
{
    GuiKeyEvent ke;
    ke.ch = ch;
    ke.key = key;
    return ke;
}

/* ============================================================
 * 生命周期
 * ============================================================ */
/* 启动后主动抢到前台，避免窗口被浏览器等程序挡住时键盘消息送不到输入框 */
static void gui_app_bringToFront(HWND hwnd)
{
    HWND foreground = GetForegroundWindow();
    DWORD foregroundTid = foreground ? GetWindowThreadProcessId(foreground, NULL) : 0;
    DWORD currentTid = GetCurrentThreadId();
    int attached = 0;

    if (hwnd == NULL) {
        return;
    }
    if (foregroundTid != 0 && foregroundTid != currentTid) {
        attached = AttachThreadInput(currentTid, foregroundTid, TRUE);
    }
    ShowWindow(hwnd, SW_SHOW);
    SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);
    if (attached) {
        AttachThreadInput(currentTid, foregroundTid, FALSE);
    }
}

int gui_app_init(AppContext *ctx)
{
    HWND hwnd;
    char titleGbk[256];

    if (ctx == NULL) {
        return 0;
    }

    /* 清空上下文（AppContext 一次定义完整，这里整体清零） */
    memset(ctx, 0, sizeof(*ctx));

    /* 业务数据结构初始化 + 载入数据与管理员口令（阶段 2 只加载不展示） */
    student_initList(&ctx->students);
    attendance_initList(&ctx->attendance);
    signin_initList(&ctx->signins);
    signin_configInit(&ctx->signinConfig);
    signin_sessionInit(&ctx->signinSession);
    signin_sessionInit(&ctx->signoutSession);
    auth_initAdminPassword();
    storage_loadAll(&ctx->students, &ctx->attendance);
    signin_load(FILE_SIGNIN, &ctx->signins);
    signin_configLoad(FILE_SIGNIN_CONFIG, &ctx->signinConfig);
    signin_sessionLoad(FILE_SIGNIN_SESSION, &ctx->signinSession);
    signin_sessionLoad(FILE_SIGNOUT_SESSION, &ctx->signoutSession);
    srand((unsigned int)time(NULL));

    /* 初始状态 */
    ctx->currentPage = PAGE_LOGIN;
    ctx->activeInput = -1;
    ctx->loginRole = 1;       /* 1=管理员 */
    ctx->selectedStatus = 1;  /* 1=出勤 */
    ctx->messageType = 0;
    ctx->messageFrames = 0;
    ctx->selectedRow = 0;
    ctx->needRedraw = 1;

    /* 创建窗口：默认 2000x1280，若桌面较小则等比收敛到可用区域 */
    {
        int initW = GUI_W, initH = GUI_H;
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        if (screenW > 100 && screenH > 100) {
            if (initW > screenW - 40) {
                initW = screenW - 40;
                initH = (int)(initW * GUI_LOGICAL_H / GUI_LOGICAL_W);
            }
            if (initH > screenH - 90) {
                initH = screenH - 90;
                initW = (int)(initH * GUI_LOGICAL_W / GUI_LOGICAL_H);
            }
        }
        hwnd = initgraph(initW, initH);
        if (hwnd == NULL) {
            return 0;
        }
        g_guiScale = (initW / (float)GUI_LOGICAL_W < initH / (float)GUI_LOGICAL_H)
                     ? (initW / (float)GUI_LOGICAL_W) : (initH / (float)GUI_LOGICAL_H);
    }
    g_hwnd = hwnd;
    /* easyX 默认窗口没有最大化按钮，补上最大化框与可拉伸边框 */
    {
        LONG_PTR style = GetWindowLongPtrA(hwnd, GWL_STYLE);
        SetWindowLongPtrA(hwnd, GWL_STYLE, style | WS_MAXIMIZEBOX | WS_THICKFRAME);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
    }
    {
        HDC dc = GetDC(hwnd);
        g_inputScale = (dc ? GetDeviceCaps(dc, LOGPIXELSX) / 96.0 : 1.0) * GUI_SCALE;
        if (dc) {
            ReleaseDC(hwnd, dc);
        }
    }

    /* 设置中文标题（UTF-8 -> GBK 后传给 ANSI 版 SetWindowTextA） */
    gui_utf8ToGbk(SYS_NAME " v1.0", titleGbk, sizeof(titleGbk));
    SetWindowTextA(hwnd, titleGbk);
    gui_app_bringToFront(hwnd);

    /* 背景与字体（高清白底主题，透明背景避免文字遮住控件填充） */
    setbkcolor(UI_BG);
    cleardevice();
    setbkmode(TRANSPARENT);
    settextstyle(20, 0, "微软雅黑");
    ui_initTheme();

    return 1;
}

void gui_app_cleanup(AppContext *ctx)
{
    if (ctx == NULL) {
        return;
    }
    student_freeList(&ctx->students);
    attendance_freeList(&ctx->attendance);
    signin_freeList(&ctx->signins);
    closegraph();
}

int gui_app_setPage(AppContext *ctx, PageId page)
{
    if (ctx == NULL) {
        return 0;
    }
    ctx->currentPage = page;
    ctx->selectedRow = 0;
    ctx->activeInput = -1;
    ctx->message[0] = '\0';
    ctx->messageType = 0;
    ctx->messageFrames = 0;
    ctx->needRedraw = 1;
    if (page == PAGE_LOGIN) {
        /* 返回登录时清空登录表单与身份选择，不保留原始数据 */
        ctx->input[0][0] = '\0';
        ctx->input[1][0] = '\0';
        ctx->input[2][0] = '\0';
        ctx->loginRole = 1;
        gui_page_resetLogin();
    }
    return 1;
}

void gui_app_toast(AppContext *ctx, const char *msg, int isError)
{
    if (ctx == NULL || msg == NULL) {
        return;
    }
    snprintf(ctx->message, sizeof(ctx->message), "%s", msg);
    ctx->messageType = isError ? 1 : 0;
    ctx->messageFrames = 120;  /* 约 2 秒（60FPS） */
    ctx->needRedraw = 1;
}

void gui_app_save(AppContext *ctx)
{
    if (ctx == NULL) {
        return;
    }
    if (storage_saveAll(&ctx->students, &ctx->attendance) &&
        signin_save(FILE_SIGNIN, &ctx->signins)) {
        gui_app_toast(ctx, "数据已保存", 0);
    } else {
        gui_app_toast(ctx, "数据保存失败", 1);
    }
}

void gui_app_quit(void)
{
    g_quitRequested = 1;
}

/* ============================================================
 * 消息主循环
 * ============================================================ */
void gui_app_run(AppContext *ctx)
{
    ExMessage msg;
    int running = 1;

    if (ctx == NULL) {
        return;
    }
    g_quitRequested = 0;

    /* 双缓冲：所有绘制先写入后台缓冲，再一次性刷新到窗口，避免每帧清屏造成闪烁 */
    BeginBatchDraw();

    while (running) {
        /* 0) 检测窗口是否已被销毁（如点击右上角 X：easyX 先销毁窗口，
         *    WM_CLOSE 不一定进入 peekmessage 队列），窗口没了就退出循环 */
        if (g_hwnd != NULL && !IsWindow(g_hwnd)) {
            break;
        }
        /* 页面“退出”按钮请求的退出 */
        if (g_quitRequested) {
            break;
        }

        /* 1) 重绘当前页面（预渲染渐变背景，单次贴图） */
        ui_drawBackground();
        gui_page_dispatchDraw(ctx);
        ctx->needRedraw = 0;

        /* 1b) 统一绘制底部 toast 提示条，并递减剩余帧数 */
        if (ctx->messageFrames > 0) {
            ui_toastBar(ctx->message, ctx->messageType, ctx->messageFrames);
            --ctx->messageFrames;
        }

        /* 1c) 将后台缓冲一次性提交到窗口 */
        FlushBatchDraw();

        /* 2) 非阻塞取消息并分发 */
        while (peekmessage(&msg, EX_MOUSE | EX_KEY | EX_CHAR | EX_WINDOW)) {
            /* 窗口关闭按钮 */
            if (msg.message == WM_CLOSE) {
                running = 0;
                break;
            }

            /* 最大化 / 还原 / 拉伸窗口：同步画布与缩放倍率 */
            if (msg.message == WM_SIZE) {
                gui_app_syncViewport(g_hwnd);
            }

            /* Esc 键退出（便于无鼠标环境验证关闭） */
            if (msg.message == WM_KEYDOWN && msg.vkcode == VK_ESCAPE) {
                running = 0;
                break;
            }

            /* 鼠标消息 -> GuiMouseEvent */
            if (msg.message == WM_LBUTTONDOWN && g_hwnd != NULL) {
                /* 点击窗口时抢回键盘焦点，避免字符消息被其他窗口吃掉 */
                SetForegroundWindow(g_hwnd);
                SetFocus(g_hwnd);
            }
            if (msg.message == WM_LBUTTONDOWN || msg.message == WM_LBUTTONUP ||
                msg.message == WM_MOUSEMOVE) {
                int type = (msg.message == WM_LBUTTONDOWN) ? 1 :
                           (msg.message == WM_LBUTTONUP) ? 2 : 3;
                int lx, ly;
                /* easyX 在 DPI 感知窗口下会二次缩放鼠标消息坐标，
                 * 直接用 Win32 光标位置换算，确保点击位置与绘制一致 */
                POINT cursor;
                if (g_hwnd != NULL && GetCursorPos(&cursor) && ScreenToClient(g_hwnd, &cursor)) {
                    lx = (int)((cursor.x - g_viewportX) / GUI_SCALE + 0.5f);
                    ly = (int)((cursor.y - g_viewportY) / GUI_SCALE + 0.5f);
                } else {
                    lx = (int)((msg.x / g_inputScale * GUI_SCALE - g_viewportX) / GUI_SCALE + 0.5f);
                    ly = (int)((msg.y / g_inputScale * GUI_SCALE - g_viewportY) / GUI_SCALE + 0.5f);
                }
                gui_page_dispatchEvent(ctx, gui_app_mouseEvent(lx, ly, type),
                                       gui_app_keyEvent(0, 0));
            } else if (msg.message == WM_MOUSEWHEEL) {
                /* 鼠标滚轮：向上/向下，坐标换算同鼠标按键 */
                int delta = msg.wheel;   /* easyX ExMessage 的滚轮增量，向上为正 */
                int lx, ly;
                POINT cursor;
                if (g_hwnd != NULL && GetCursorPos(&cursor) && ScreenToClient(g_hwnd, &cursor)) {
                    lx = (int)((cursor.x - g_viewportX) / GUI_SCALE + 0.5f);
                    ly = (int)((cursor.y - g_viewportY) / GUI_SCALE + 0.5f);
                } else {
                    lx = (int)((msg.x / g_inputScale * GUI_SCALE - g_viewportX) / GUI_SCALE + 0.5f);
                    ly = (int)((msg.y / g_inputScale * GUI_SCALE - g_viewportY) / GUI_SCALE + 0.5f);
                }
                gui_page_dispatchEvent(ctx, gui_app_mouseEvent(
                    lx, ly, delta > 0 ? ME_WHEEL_UP : ME_WHEEL_DOWN),
                    gui_app_keyEvent(0, 0));
            } else if (msg.message == WM_CHAR) {
                /* 字符消息 -> GuiKeyEvent */
                gui_page_dispatchEvent(ctx, gui_app_mouseEvent(0, 0, 0),
                                       gui_app_keyEvent((int)msg.ch, 0));
            } else if (msg.message == WM_KEYDOWN) {
                /* 其它按键 -> GuiKeyEvent.key */
                gui_page_dispatchEvent(ctx, gui_app_mouseEvent(0, 0, 0),
                                       gui_app_keyEvent(0, (int)msg.vkcode));
            }
        }

        /* 3) 控帧：约 60FPS，避免占满 CPU */
        Sleep(16);
    }

    EndBatchDraw();
}

/* ============================================================
 * 程序入口（普通 main，不用 wWinMain）
 * ============================================================ */
int main(void)
{
    AppContext ctx;

    /* 声明 DPI 感知：2000x1280 为原生像素，避免系统 200% 缩放导致模糊与坐标错位 */
    {
        typedef void *DPI_AWARENESS_CONTEXT;
        typedef BOOL (WINAPI *SetDpiCtxFn)(DPI_AWARENESS_CONTEXT);
        HMODULE u32 = LoadLibraryA("user32.dll");
        FARPROC proc = u32 ? GetProcAddress(u32, "SetProcessDpiAwarenessContext") : NULL;
        SetDpiCtxFn setCtx = (SetDpiCtxFn)(void *)proc;
        if (setCtx != NULL) {
            setCtx((DPI_AWARENESS_CONTEXT)-4);  /* PER_MONITOR_AWARE_V2 */
        } else {
            SetProcessDPIAware();
        }
    }

    if (!gui_app_init(&ctx)) {
        return 1;
    }
    gui_app_run(&ctx);
    gui_app_cleanup(&ctx);
    return 0;
}
