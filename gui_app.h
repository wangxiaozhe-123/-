/*
 * gui_app.h
 * 班级考勤管理系统 GUI 版 —— 应用骨架头文件
 *
 * 职责：页面枚举、事件结构、全局上下文 AppContext、gui_app 模块函数声明
 * 依赖：attendance_system.h（复用业务层数据结构与宏）
 * 技术：C++11 / easyX，业务层保持纯 C，两者经 extern "C" 桥接
 *
 * 对应 gui_design.md 第 5.1~5.3 节与第 6.1 节
 */

#ifndef GUI_APP_H
#define GUI_APP_H

#include "attendance_system.h"

/* ============================================================
 * 高清画布与统一缩放
 * 逻辑布局 1000x640，默认按 2.0 倍渲染为 2000x1280 原生像素窗口；
 * 窗口最大化/拉伸时 g_guiScale 动态适配客户区，页面布局零改动
 * ============================================================ */
#define GUI_LOGICAL_W     1000
#define GUI_LOGICAL_H     640
#define GUI_DEFAULT_SCALE 2.0f
#define GUI_W             ((int)(GUI_LOGICAL_W * GUI_DEFAULT_SCALE))
#define GUI_H             ((int)(GUI_LOGICAL_H * GUI_DEFAULT_SCALE))

extern float g_guiScale;          /* 当前渲染缩放倍率（最大化时动态更新） */
extern int   g_viewportX;         /* 内容居中后的物理像素偏移 */
extern int   g_viewportY;
#define GUI_SCALE       g_guiScale

/* ============================================================
 * 5.1 页面枚举 PageId
 * ============================================================ */
typedef enum {
    PAGE_LOGIN = 0,        /* 登录页 */
    PAGE_ADMIN_HOME,       /* 管理员主页（顶部导航） */
    PAGE_STUDENT_MANAGE,   /* 学生管理 */
    PAGE_ATTENDANCE,       /* 考勤登记 / 修改 / 删除 */
    PAGE_QUERY,            /* 考勤查询 */
    PAGE_STATS,            /* 出勤统计 */
    PAGE_WARNING,          /* 考勤预警 */
    PAGE_DATA_IO,          /* 数据保存与备份 */
    PAGE_PASSWORD,         /* 修改管理员口令 */
    PAGE_STUDENT_HOME,     /* 学生主页（导航） */
    PAGE_STUDENT_SELF,     /* 学生本人考勤与统计 */
    PAGE_STUDENT_PASSWORD, /* 学生修改登录密码 */
    PAGE_SIGNIN,           /* 课堂签到（二维码/位置/手势/拍照） */
    PAGE_SIGNOUT,          /* 课堂签退 */
    PAGE_SIGNIN_QUERY,     /* 签到记录查询 */
    PAGE_SIGNIN_STATS,     /* 签到出勤统计 */
    PAGE_SIGNIN_CONFIG,    /* 签到规则设置 */
    PAGE_RANDOM_CALL,      /* 随机点名 */
    PAGE_HEATMAP,          /* 出勤热力图 */
    PAGE_DASHBOARD,        /* 课堂数据仪表盘 */
    PAGE_GROUPING,         /* 智能课堂分组 */
    PAGE_REPORT,           /* 一键考勤报告 */
    PAGE_SIGNIN_ADMIN,     /* 教师补签与签到状态管理 */
    PAGE_STUDENT_SIGNIN,   /* 学生课堂签到（仅四种方式，无发布/补签） */
    PAGE_STUDENT_SIGNOUT,  /* 学生扫码签退（仅扫码，不可刷新二维码） */
    PAGE_SIGNOUT_ADMIN     /* 教师补签退与签退状态管理 */
} PageId;

/* ============================================================
 * 5.2 事件结构（不暴露 easyX 类型，gui_page/widget 不依赖 graphics.h）
 * ============================================================ */
typedef struct {
    int x, y;    /* 鼠标坐标 */
    int type;    /* 0=无 1=左键按下 2=左键抬起 3=移动 */
} GuiMouseEvent;

typedef struct {
    int ch;      /* 可打印字符，0 表示无 */
    int key;     /* 特殊键码，如退格、回车、Esc */
} GuiKeyEvent;

/* 鼠标事件类型 */
#define ME_NONE       0
#define ME_LDOWN      1
#define ME_LUP        2
#define ME_MOVE       3
#define ME_WHEEL_UP   4
#define ME_WHEEL_DOWN 5

/* ============================================================
 * 5.3 全局上下文 AppContext（一次定义完整，后续阶段只填充不重构）
 * ============================================================ */
typedef struct {
    StudentList    students;       /* 复用业务层的数据结构 */
    AttendanceList attendance;
    SigninList     signins;        /* 签到/签退记录 */
    SigninConfig   signinConfig;   /* 签到规则 */
    SigninSession  signinSession;  /* 教师发布的签到场次（学生端只读） */
    SigninSession  signoutSession; /* 教师发布的签退场次（学生端只读） */
    Session        session;        /* 当前登录身份 */
    PageId         currentPage;    /* 当前显示页面 */

    /* 各页面共享的临时 UI 状态 */
    char           message[256];   /* 底部提示条文字 */
    int            messageType;    /* 0=普通 1=错误 */
    int            messageFrames;  /* 提示条剩余显示帧数 */
    int            selectedRow;    /* 表格当前选中行 */
    int            needRedraw;     /* 是否需要重绘 */

    /* 登录 / 表单输入缓冲 */
    char           input[3][MAX_PASSWORD_LEN];
    int            activeInput;    /* 当前聚焦的输入框序号，-1 表示无 */
    int            loginRole;      /* 1=管理员 2=学生 */
    int            selectedStatus; /* 考勤状态下拉选中项 1~4 */
} AppContext;

/* ============================================================
 * 6.1 gui_app 模块函数声明
 * ============================================================ */

/* 生命周期 */
int  gui_app_init(AppContext *ctx);
void gui_app_run(AppContext *ctx);
void gui_app_cleanup(AppContext *ctx);

/* 页面 / 提示 / 保存 */
int  gui_app_setPage(AppContext *ctx, PageId page);
void gui_app_toast(AppContext *ctx, const char *msg, int isError);
void gui_app_save(AppContext *ctx);

/* 请求退出主循环（供页面“退出”按钮调用） */
void gui_app_quit(void);

/* 事件构造（消息循环内部使用） */
GuiMouseEvent gui_app_mouseEvent(int x, int y, int type);
GuiKeyEvent   gui_app_keyEvent(int ch, int key);

/* 中文显示：UTF-8 -> GBK 转换 + 统一文本输出 */
void gui_utf8ToGbk(const char *src, char *dst, int dstSize);
void gui_textOut(int x, int y, const char *utf8, int color);

#endif /* GUI_APP_H */
