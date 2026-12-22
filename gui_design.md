# 班级考勤管理系统 GUI 版 —— 文件结构与函数扩展方案

> 文档状态：讨论稿 v0.1（基于路线 A）
> 项目目录：`D:\IOT-pro`
> 路线 A：界面层改用 C++（easyX），业务层保持纯 C，两者通过 `extern "C"` 桥接
> 界面形态：**单窗口多页面**（顶部导航切换视图），已确认
> 依赖现状：`attendance_system.c` 已由 CodeBuddy 完成控制台版全部实现（2272 行）
> 命名约定：文件名、目录名、函数名统一英文；新增 C++ 文件用 `.cpp` 对应 `.h`

---

## 1. 方案总览

### 1.1 一句话概括

**业务层一行不改（只加两处预处理宏），GUI 层全部新建；C++ 只负责"画界面 + 收事件"，所有数据计算仍由原来的 C 函数完成。**

### 1.2 三个核心决策

| 决策 | 内容 | 理由 |
|---|---|---|
| 复用策略 | 纯数据/计算函数直接复用；混了控制台交互的函数由 GUI 重写外壳、底层仍调纯函数 | 业务规则只有一份，避免两套逻辑不一致 |
| 桥接机制 | 头文件加 `extern "C"` 包裹；C 用 gcc 编译，C++ 用 g++ 编译，最后用 g++ 链接 | 让 C++ 能按 C 的符号规则调用业务函数 |
| 界面结构 | 一个窗口 + `PageId` 页面枚举 + 事件分发；控件全部自绘 | easyX 没有现成控件，单窗口多页面结构最简单 |

### 1.3 分层架构

```text
┌─────────────────────────────────────────────┐
│  GUI 界面层（C++ / easyX）                    │
│  gui_app      入口 / 消息循环 / 全局上下文      │
│  gui_page     11 个页面的绘制与事件处理         │
│  gui_widget   自绘控件：按钮/输入框/下拉框/表格  │
├─────────────────────────────────────────────┤
│  桥接层  extern "C"（在 attendance_system.h）  │
├─────────────────────────────────────────────┤
│  业务层（纯 C99，现有代码）                     │
│  utils / student / attendance / stats         │
│  storage / auth                               │
├─────────────────────────────────────────────┤
│  数据层  students.csv / attendance.csv         │
│          admin_password.txt（两版共用）         │
└─────────────────────────────────────────────┘
```

关键收益：数据结构、统计口径（迟到算旷课、请假 ≥3 计入旷课、旷课 >3 预警）、CSV 格式全部沿用控制台版，**不需要重新设计业务规则**。

---

## 2. 复用分析：现有代码怎么处理

这是整个方案最关键的一步。现有 `attendance_system.c` 里的函数分三类，处理方式完全不同。

### 2.1 A 类：可直接复用（纯数据/计算，不碰控制台）

| 模块 | 可复用函数 |
|---|---|
| utils | `utils_validateDate`、`utils_validateSession`、`utils_validateStatusChoice`、`utils_statusToString`、`utils_stringToStatus`、`utils_splitCsv`、`utils_trim` |
| student | `student_initList`、`student_freeList`、`student_exists`、`student_findById`、`student_findByName`、`student_add`、`student_modifyName`、`student_deleteById`、`student_sortById` |
| attendance | `attendance_initList`、`attendance_freeList`、`attendance_findExact`、`attendance_addRecord`、`attendance_modifyStatus`、`attendance_deleteRecord`、`attendance_deleteByStudent`、`attendance_queryByStudent`、`attendance_queryByDate`、`attendance_queryByStatus` |
| stats | `stats_calcStudent`、`stats_calcClassByDate`、`stats_calcClassAll`、`stats_countTruantByStudent`、`stats_getWarningList` |
| storage | 全部 `storage_*` 函数（读写、备份、恢复、`storage_loadAll`/`saveAll`/`backupAll`） |
| auth | `auth_initAdminPassword`、`auth_verifyAdminPassword`、`auth_isAdmin` |

这些函数 GUI 层通过头文件直接调用，行为与控制台版完全一致。

### 2.2 B 类：不能复用（内部耦合了控制台输入/输出）

| 函数 | 耦合点 | GUI 版处理 |
|---|---|---|
| `utils_readIntInRange` / `utils_readString` / `utils_readNonEmptyString` | 内部用 `scanf`/`fgets` 等待键盘 | 用自绘 `TextBox` + `ComboBox` 替代 |
| `utils_confirm` / `utils_pause` / `utils_clearScreen` | 控制台确认与清屏 | 用 GUI 确认弹窗 / toast 替代 |
| `ui_*` 全部函数 | `printf` 菜单输出 | 用 `gui_page_*` 全部重写 |
| `main` / `app_*`（静态） | 控制台主循环 | 用 `gui_app_*` 重写 |
| `auth_selectRole` / `auth_loginAdmin` / `auth_identifyStudent` | 混了 `utils_readString` 和 `printf` | GUI 版重写登录流程，底层调 `auth_verifyAdminPassword` / `student_exists` |
| `auth_changeAdminPassword` | 混了三次 `readString` + `ui_showError` | GUI 版重写改密流程，底层调 `auth_verifyAdminPassword` / `storage_saveAdminPassword` |
| `attendance_registerBatch` | 内部循环 `printf` + `readIntInRange` 逐个问状态 | GUI 版重写批量登记，底层调 `attendance_addRecord` |

> **特别注意**：`auth_changeAdminPassword`、`auth_identifyStudent`、`attendance_registerBatch` 名字像业务函数，实际内部直接读写控制台。GUI 程序里若误调用，`readString` 会阻塞等待一个图形程序里根本不存在的控制台输入。这是移植时最容易踩的坑。

### 2.3 C 类：需要小改动才能共存

| 文件 | 改动 | 目的 |
|---|---|---|
| `attendance_system.h` | 用 `#ifdef __cplusplus extern "C" { ... }` 包裹全部函数声明 | 让 C++ 编译器按 C 链接规则解析这些声明，才能链接成功 |
| `attendance_system.c` | 把 `main` 函数用 `#ifndef GUI_BUILD ... #endif` 包起来 | GUI 版编译时定义 `GUI_BUILD`，排除控制台 `main`，避免与 GUI 入口函数冲突 |

除此之外，业务函数体**一律不动**。控制台版照常编译（不定义 `GUI_BUILD`），两版共存。

---

## 3. 完整文件结构

### 3.1 目录树

```text
D:\IOT-pro\
├── attendance_system.h       [修改] 加 extern "C" 桥接宏
├── attendance_system.c       [修改] main 加 GUI_BUILD 保护
├── attendance_system.exe     [保留] 控制台版可执行文件
├── gui_app.h                 [新增] GUI 上下文、页面枚举、入口相关声明
├── gui_app.cpp               [新增] WinMain/main、easyX 初始化、消息循环、编码转换
├── gui_widget.h              [新增] 自绘控件结构体与函数声明
├── gui_widget.cpp            [新增] 按钮/输入框/下拉框/表格的绘制与命中检测
├── gui_page.h                [新增] 11 个页面的绘制/事件函数声明
├── gui_page.cpp              [新增] 11 个页面的具体实现
├── lib\
│   └── easyx\
│       ├── include\          [新增] 官方 easyX 头文件（graphics.h 等）
│       └── lib64\            [新增] easyX 静态库（easyx.lib 等）
├── Makefile                  [修改] 增加 gui / gui-run / gui-clean 目标
├── build.bat                 [修改] 增加一个 GUI 构建菜单项
├── .vscode\
│   ├── tasks.json            [修改] 增加 build-gui / run-gui 任务
│   └── c_cpp_properties.json [修改] 增加 C++ 与 easyX 头文件路径
├── students.csv              [保留] 两版共用
├── attendance.csv            [保留] 两版共用
├── admin_password.txt        [保留] 两版共用
├── gui_design.md             [新增] 本方案文档
├── system_analysis.md        [保留]
└── function_partition.md     [保留]
```

### 3.2 新增文件职责

| 文件 | 职责 | 依赖 |
|---|---|---|
| `gui_app.h/.cpp` | 程序入口、easyX 窗口初始化、消息循环、`AppContext` 生命周期、中文编码转换、保存/提示等通用服务 | easyX、`attendance_system.h` |
| `gui_widget.h/.cpp` | 可复用自绘控件：按钮、单行输入框、下拉框、表格、面板、标签、命中检测 | easyX、`gui_app.h`（消息结构） |
| `gui_page.h/.cpp` | 登录页与 10 个功能页的布局绘制和事件处理；按 `PageId` 分发 | `gui_widget.h`、`attendance_system.h` |

### 3.3 为什么这样拆

- 沿用"一个实现文件对应一个头文件"规范（C++ 里即 `.cpp` 配 `.h`）；
- 控件层独立出来，页面层就不用重复写"画按钮 + 判断点击"，11 个页面共享同一套控件；
- GUI 文件全部用 `gui_` 前缀，与业务函数前缀（`student_`/`attendance_` 等）区分，读代码时一眼能分清"界面代码"和"业务代码"。

---

## 4. 桥接机制：`extern "C"` 与双 main 处理

### 4.1 头文件桥接（在 `attendance_system.h` 中）

在所有函数声明前后加条件编译：

```c
#ifdef __cplusplus
extern "C" {
#endif

/* ---- M02 ~ M08 全部函数声明保持原样 ---- */

#ifdef __cplusplus
}
#endif
```

原理：
- gcc 编译 `.c` 时 `__cplusplus` 未定义，声明就是普通 C，函数符号为 C 风格（如 `student_add`）；
- g++ 编译 `.cpp` 时 `__cplusplus` 已定义，`extern "C"` 告诉 C++ 编译器这些函数按 C 符号查找，链接时才能对上；
- 枚举、结构体、`typedef` 放在块内外都可以（C++ 允许），为清晰起见只包裹函数声明区。

### 4.2 排除控制台 main（在 `attendance_system.c` 末尾）

```c
#ifndef GUI_BUILD
int main(void)
{
    return app_run();
}
#endif
```

GUI 版编译时给 gcc 加 `-DGUI_BUILD`，控制台 `main` 不参与编译；GUI 的入口在 `gui_app.cpp` 中，全程序只有一个入口函数，链接不冲突。控制台版不加这个宏，行为完全不变。

### 4.3 编译与链接流程

```bash
# 1. 业务层：C 编译器，定义 GUI_BUILD 排除控制台 main
gcc -std=c99 -DGUI_BUILD -c attendance_system.c -o attendance_system.o

# 2. GUI 层：C++ 编译器，头文件路径指向 easyX
g++ -std=c++11 -c -Ilib/easyx/include gui_app.cpp     -o gui_app.o
g++ -std=c++11 -c -Ilib/easyx/include gui_widget.cpp  -o gui_widget.o
g++ -std=c++11 -c -Ilib/easyx/include gui_page.cpp    -o gui_page.o

# 3. 链接：必须用 g++（easyX 是 C++ 库），并链接 easyX 与系统库
g++ -o attendance_gui.exe gui_app.o gui_widget.o gui_page.o attendance_system.o \
    -Llib/easyx/lib64 -leasyx -lgdi32 -lole32 -lcomdlg32
```

> 链接器必须用 `g++`，不能用 `gcc`——否则 easyX 的 C++ 运行库符号无法解析。这是路线 A 相对控制台版最重要的构建差异。

---

## 5. GUI 版新增数据结构

均定义在 `gui_app.h` / `gui_widget.h` 中。

### 5.1 页面枚举 `PageId`

```c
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
    PAGE_STUDENT_SELF      /* 学生本人考勤与统计 */
} PageId;
```

### 5.2 事件结构（GUI 层自定义，避免头文件直接暴露 easyX 类型）

```c
typedef struct {
    int x, y;    /* 鼠标坐标 */
    int type;    /* 0=无 1=左键按下 2=左键抬起 3=移动 */
} GuiMouseEvent;

typedef struct {
    int ch;      /* 可打印字符，0 表示无 */
    int key;     /* 特殊键码，如退格、回车、Esc */
} GuiKeyEvent;
```

`gui_app.cpp` 负责把 easyX 的 `MOUSEMSG` / `_getch()` 转换成这两个结构，再交给页面处理。好处是 `gui_widget.h` / `gui_page.h` 不必依赖 `graphics.h`，结构更独立。

### 5.3 全局上下文 `AppContext`

```c
typedef struct {
    StudentList   students;       /* 复用业务层的数据结构 */
    AttendanceList attendance;
    Session       session;        /* 当前登录身份 */
    PageId        currentPage;    /* 当前显示页面 */

    /* 各页面共享的临时 UI 状态 */
    char          message[256];   /* 底部提示条文字 */
    int           messageType;    /* 0=普通 1=错误 */
    int           messageFrames;  /* 提示条剩余显示帧数 */
    int           selectedRow;    /* 表格当前选中行 */
    int           needRedraw;     /* 是否需要重绘 */

    /* 登录 / 表单输入缓冲 */
    char          input[3][MAX_PASSWORD_LEN];
    int           activeInput;    /* 当前聚焦的输入框序号，-1 表示无 */
    int           loginRole;      /* 1=管理员 2=学生 */
    int           selectedStatus; /* 考勤状态下拉选中项 1~4 */
} AppContext;
```

设计要点：`AppContext` 替代原本散落的全局变量，把"业务数据 + 界面状态"集中管理，所有 `gui_page_*` 函数只通过它交换数据。

### 5.4 自绘控件结构

```c
typedef struct {
    int x, y, w, h;
    const char *label;
    int hovered, pressed;
} Button;

typedef struct {
    int x, y, w, h;
    char text[MAX_PASSWORD_LEN];
    int maxLen, cursorPos, active;
    const char *hint;            /* 占位提示文字 */
} TextBox;

typedef struct {
    int x, y, w, h;
    const char *items[8];        /* 最多 8 个选项 */
    int itemCount, selected, expanded;
} ComboBox;

typedef struct {
    int x, y, w, h;
    const char *headers[6];      /* 列标题 */
    int colWidths[6];
    int colCount;
    int rowHeight;
} TableView;
```

---

## 6. 函数扩展方案

以下按模块给出每个新增函数的 **函数名、参数、返回值、功能**，格式与 `function_partition.md` 一致。

### 6.1 `gui_app` 模块（入口、上下文、公共服务）

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `int gui_app_init(AppContext *ctx)` | `ctx`：全局上下文指针 | `1` 成功；`0` 失败 | 初始化 easyX 窗口（建议 1000×640）、调用 `auth_initAdminPassword` 与 `storage_loadAll` 载入数据、清空上下文、设置初始页面 `PAGE_LOGIN` |
| `void gui_app_run(AppContext *ctx)` | `ctx`：全局上下文指针 | 无 | 消息主循环：重绘当前页面 → 取鼠标/键盘事件 → 转换为 `GuiMouseEvent`/`GuiKeyEvent` → 分发给页面处理，直到收到退出事件 |
| `void gui_app_cleanup(AppContext *ctx)` | `ctx`：全局上下文指针 | 无 | 调用 `student_freeList`/`attendance_freeList` 释放内存，调用 `closegraph` 关闭图形窗口 |
| `int gui_app_setPage(AppContext *ctx, PageId page)` | `ctx`；`page`：目标页面 | `1` 成功；`0` 忽略 | 切换当前页面，清空表单缓冲与选中行等临时状态，置重绘标志 |
| `void gui_app_toast(AppContext *ctx, const char *msg, int isError)` | `ctx`；`msg`：提示文字；`isError`：0 普通 / 1 错误 | 无 | 在窗口底部显示提示条，保留若干帧后自动消失（替代控制台的 `ui_showMessage`/`ui_showError`） |
| `void gui_app_save(AppContext *ctx)` | `ctx`：全局上下文指针 | 无 | 调用 `storage_saveAll` 保存内存数据到 CSV，并用 toast 反馈结果 |
| `GuiMouseEvent gui_app_mouseEvent(int x, int y, int type)` | 坐标与事件类型 | 事件结构 | 构造鼠标事件（内部辅助函数，供消息循环调用） |
| `GuiKeyEvent gui_app_keyEvent(int ch, int key)` | 字符与键码 | 事件结构 | 构造键盘事件（内部辅助函数） |
| `void gui_utf8ToGbk(const char *src, char *dst, int dstSize)` | `src`：UTF-8 字符串；`dst`：输出缓冲；`dstSize`：缓冲大小 | 无 | 将 UTF-8 编码中文转换为 easyX 可显示的 GBK 编码，解决 CSV 中文乱码 |
| `void gui_textOut(int x, int y, const char *utf8, int color)` | 坐标；`utf8`：UTF-8 文本；`color`：颜色值 | 无 | 封装编码转换 + `setcolor` + `outtextxy`，全项目中文输出统一走这里 |
| `int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)` | Windows 标准入口参数 | 退出码 | 程序入口：声明 `AppContext`，依次调用 `gui_app_init` → `gui_app_run` → `gui_app_cleanup` |

> Windows 入口也可以用普通 `int main()`，便于保留控制台窗口看调试信息；若希望双击运行不弹黑框，再用 `wWinMain` 并把构建参数改为 `-mwindows`。建议第一版先用 `main()`，调试更方便。

### 6.2 `gui_widget` 模块（自绘控件）

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void widget_buttonInit(Button *btn, int x, int y, int w, int h, const char *label)` | 按钮指针、位置尺寸、文字 | 无 | 初始化按钮结构 |
| `int widget_button(Button *btn, GuiMouseEvent me)` | `btn`；`me`：鼠标事件 | `1` 被点击；`0` 未点击 | 绘制按钮（含悬停/按下视觉反馈）并检测本次事件是否命中点击 |
| `void widget_textBoxInit(TextBox *tb, int x, int y, int w, int h, int maxLen, const char *hint)` | 输入框指针、位置尺寸、容量、占位提示 | 无 | 初始化单行输入框 |
| `void widget_textBoxDraw(TextBox *tb)` | `tb`：输入框指针 | 无 | 绘制输入框，聚焦时高亮边框并显示光标，空内容时显示占位提示 |
| `int widget_textBoxInput(TextBox *tb, GuiKeyEvent ke)` | `tb`；`ke`：键盘事件 | `1` 内容变化；`0` 无变化 | 处理输入：可打印字符追加、退格删除、回车提交，但不做业务校验 |
| `void widget_textBoxClear(TextBox *tb)` | `tb`：输入框指针 | 无 | 清空输入框缓冲并把光标归零 |
| `void widget_comboBoxInit(ComboBox *cb, int x, int y, int w, int h, const char *items[], int n, int selected)` | 下拉框指针、位置尺寸、选项数组、数量、默认项 | 无 | 初始化下拉框 |
| `int widget_comboBox(ComboBox *cb, GuiMouseEvent me)` | `cb`；`me`：鼠标事件 | 选中项索引；`-1` 表示未选/未变 | 绘制下拉框，点击时展开选项列表并检测选择 |
| `const char *widget_comboBoxText(const ComboBox *cb)` | `cb`：下拉框指针 | 当前选项文字（字符串常量） | 返回当前选中项的文本，供页面取值 |
| `void widget_tableInit(TableView *tv, int x, int y, int w, int h, const char *headers[], int colWidths[], int n)` | 表格指针、区域、列标题、列宽、列数 | 无 | 初始化表格的列结构 |
| `void widget_tableDraw(TableView *tv, char *rows[][6], int rowCount, int selectedRow)` | `tv`；`rows`：二维字符串数据；行数；选中行 | 无 | 以报表模式绘制表格：表头高亮、斑马纹、选中行高亮，超出可视区显示滚动提示 |
| `int widget_tableHitRow(TableView *tv, GuiMouseEvent me)` | `tv`；`me`：鼠标事件 | 行索引；`-1` 未命中 | 判断点击落在哪一行，供"选中学生/记录"使用 |
| `int widget_hitRect(int x, int y, int w, int h, int mx, int my)` | 矩形参数与鼠标坐标 | `1` 命中；`0` 未命中 | 通用矩形命中检测，所有控件复用 |
| `void widget_panel(int x, int y, int w, int h, const char *title)` | 区域参数与标题 | 无 | 绘制带标题的分组面板边框 |
| `void widget_label(int x, int y, const char *utf8, int color)` | 坐标；UTF-8 文本；颜色 | 无 | 输出一行中文标签，内部调用 `gui_textOut` |
| `void widget_navBar(AppContext *ctx, const char *labels[], PageId pages[], int n)` | `ctx`；导航文字数组、页面数组、数量 | 无 | 绘制顶部导航栏并高亮当前页，管理员主页与学生主页共用 |

### 6.3 `gui_page` 模块（页面绘制与事件）

所有页面函数统一采用两个一对的签名：

```c
void gui_page_drawXxx(AppContext *ctx);
void gui_page_handleXxx(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke);
```

**统一分发函数**

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void gui_page_dispatchDraw(AppContext *ctx)` | `ctx`：全局上下文 | 无 | 按 `ctx->currentPage` 调用对应页面的 draw 函数 |
| `void gui_page_dispatchEvent(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke)` | `ctx`；鼠标事件；键盘事件 | 无 | 按 `ctx->currentPage` 调用对应页面的 handle 函数 |

**登录页**

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void gui_page_drawLogin(AppContext *ctx)` | `ctx` | 无 | 绘制角色选择（管理员/学生）、口令或学号输入框、登录与退出按钮 |
| `void gui_page_handleLogin(AppContext *ctx, GuiMouseEvent me, GuiKeyEvent ke)` | `ctx`；鼠标事件；键盘事件 | 无 | 处理角色切换、输入与提交：管理员调 `auth_verifyAdminPassword`，学生调 `student_exists`，成功后 `gui_app_setPage` 跳主页 |

**管理员主页与各功能页**

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void gui_page_drawAdminHome(AppContext *ctx)` / `gui_page_handleAdminHome(...)` | `ctx`（+事件） | 无 | 管理员导航主页：顶部导航 + 欢迎信息 + 各功能快捷入口，点击导航切换页面 |
| `void gui_page_drawStudentManage(AppContext *ctx)` / `gui_page_handleStudentManage(...)` | `ctx`（+事件） | 无 | 学生列表表格 + 学号/姓名输入框 + 添加/修改/删除/排序按钮；底层调 `student_add`/`modifyName`/`deleteById`/`sortById`；删除前弹确认，并级联调 `attendance_deleteByStudent` |
| `void gui_page_drawAttendance(AppContext *ctx)` / `gui_page_handleAttendance(...)` | `ctx`（+事件） | 无 | 考勤登记/修改/删除：日期与课次输入框、状态下拉框、学生列表；登记按行选状态后调 `attendance_addRecord`（重写 `attendance_registerBatch` 的流程），修改调 `attendance_modifyStatus`，删除调 `attendance_deleteRecord` |
| `void gui_page_drawQuery(AppContext *ctx)` / `gui_page_handleQuery(...)` | `ctx`（+事件） | 无 | 查询条件（按学号/日期/状态）与结果表格；调 `attendance_queryByStudent`/`ByDate`/`ByStatus`，结果填入表格 |
| `void gui_page_drawStats(AppContext *ctx)` / `gui_page_handleStats(...)` | `ctx`（+事件） | 无 | 个人统计（选学生）与班级统计（选日期或全部）；调 `stats_calcStudent`/`calcClassByDate`/`calcClassAll` 并显示 |
| `void gui_page_drawWarning(AppContext *ctx)` / `gui_page_handleWarning(...)` | `ctx`（+事件） | 无 | 旷课超标名单表格；调 `stats_getWarningList` 刷新，超标行红色高亮并显示"旷课次数超标" |
| `void gui_page_drawDataIo(AppContext *ctx)` / `gui_page_handleDataIo(...)` | `ctx`（+事件） | 无 | 保存、TXT 备份、从备份恢复、退出按钮；调 `storage_saveAll`/`backupAll`/`restore*`，结果用 toast 反馈 |
| `void gui_page_drawPassword(AppContext *ctx)` / `gui_page_handlePassword(...)` | `ctx`（+事件） | 无 | 原口令/新口令/确认新口令三个输入框；校验原口令（`auth_verifyAdminPassword`）、两次一致、非空后调 `storage_saveAdminPassword`（重写 `auth_changeAdminPassword` 的流程） |

**学生页面**

| 函数名 | 参数 | 返回值 | 功能 |
|---|---|---|---|
| `void gui_page_drawStudentHome(AppContext *ctx)` / `gui_page_handleStudentHome(...)` | `ctx`（+事件） | 无 | 学生导航主页：仅"本人考勤"与"本人统计"两个入口，无班级统计入口 |
| `void gui_page_drawStudentSelf(AppContext *ctx)` / `gui_page_handleStudentSelf(...)` | `ctx`（+事件） | 无 | 显示当前登录学号的本人考勤记录与统计；调 `attendance_queryByStudent` 与 `stats_calcStudent`，只有这两项功能 |

---

## 7. 单窗口多页面与事件循环

### 7.1 窗口布局（以管理员主页为例）

```text
┌──────────────────────────────────────────────────────────┐
│  班级考勤管理系统                          管理员：admin   │  ← 标题栏
├──────┬──────┬──────┬──────┬──────┬──────┬──────┬─────────┤
│学生  │考勤  │查询  │统计  │预警  │数据  │修改  │ 退出    │  ← widget_navBar
│管理  │登记  │      │      │      │备份  │口令  │         │
├──────┴──────┴──────┴──────┴──────┴──────┴──────┴─────────┤
│                                                          │
│                   当前页面内容区                           │
│           （表格 / 表单 / 统计数字卡片）                    │
│                                                          │
├──────────────────────────────────────────────────────────┤
│  [提示条] 操作成功 / [错误] 学号不能为空                    │  ← toast
└──────────────────────────────────────────────────────────┘
```

学生登录后导航只保留"本人考勤""本人统计""返回登录"，不出现管理类入口——与控制台版权限口径一致。

### 7.2 事件循环伪代码

```text
gui_app_run(ctx):
    while true:
        gui_page_dispatchDraw(ctx)              # 按当前页面绘制
        if peekmessage(鼠标消息):
            me = 转换(GuiMouseEvent)
            gui_page_dispatchEvent(ctx, me, 空键盘事件)
        if _kbhit():
            ke = 转换(GuiKeyEvent)
            gui_page_dispatchEvent(ctx, 空鼠标事件, ke)
        if 退出标志: break
        Sleep(16)                               # 约 60 FPS，避免占满 CPU
```

### 7.3 两个典型流程

**管理员登记考勤**

```text
登录页输入 admin123 → auth_verifyAdminPassword → PAGE_ADMIN_HOME
→ 点"考勤登记" → PAGE_ATTENDANCE
→ 输入日期、课次（utils_validateSession 校验）→ 逐行选状态
→ attendance_addRecord → gui_app_toast("登记成功") → gui_app_save
```

**学生查本人考勤**

```text
登录页选"学生" → 输入学号 → student_exists → PAGE_STUDENT_HOME
→ 点"本人考勤" → PAGE_STUDENT_SELF
→ attendance_queryByStudent(session.studentId) + stats_calcStudent
→ widget_tableDraw 显示记录与出勤率
```

---

## 8. 中文显示处理（必须提前解决）

这是一个容易在后期才暴露的问题：

- CSV 数据是 **UTF-8** 编码（控制台版写入时带 BOM）；
- easyX 非 Unicode 版的 `outtextxy` 按 **GBK（系统 ANSI 代码页）** 解释 `char *`；
- 直接把 CSV 读出的 UTF-8 中文交给 `outtextxy`，会显示乱码。

**方案**：在 `gui_app.cpp` 中实现 `gui_utf8ToGbk()`，用 Windows API `MultiByteToWideChar(CP_UTF8, ...)` + `WideCharToMultiByte(CP_ACP, ...)` 转换；所有中文输出统一走 `gui_textOut()`，页面层不直接调用 `outtextxy`。这样只需要在一处解决编码问题。

> 备选：用 easyX 宽字符版 + `setlocale(LC_ALL, "zh-CN")`，但编码处理更分散，不如统一转换函数直观。

---

## 9. 构建配置改动

### 9.1 easyX 库放置

把此前验证用的 `easyx4mingw` 压缩包中的 `include\` 与 `lib64\` 放到 `D:\IOT-pro\lib\easyx\` 下。该版本明确支持当前编译器（MinGW-w64 / GCC 13.2.0 / win32-seh / MSVCRT），验证时已实测可编译运行。

### 9.2 Makefile 增加目标

```makefile
CXX      := g++
EASYX_INC := -Ilib/easyx/include
EASYX_LIB := -Llib/easyx/lib64 -leasyx -lgdi32 -lole32 -lcomdlg32
GUI_OBJS  := gui_app.o gui_widget.o gui_page.o attendance_system.o

gui: $(GUI_OBJS)
	$(CXX) -o attendance_gui.exe $(GUI_OBJS) $(EASYX_LIB)

%.o: %.cpp
	$(CXX) -std=c++11 $(EASYX_INC) -c $< -o $@

attendance_system.o: attendance_system.c attendance_system.h
	$(CC) -std=c99 -DGUI_BUILD -c $< -o $@
```

### 9.3 VS Code 配置

- `tasks.json`：新增 `build-gui`（编译 GUI 版）与 `run-gui` 任务；原 `build` 保持控制台版不变；
- `c_cpp_properties.json`：为 C++ 增加 `cppStandard: c++11` 与 `includePath` 中的 `lib/easyx/include`；
- 两套可执行文件分开命名：`attendance_system.exe`（控制台）、`attendance_gui.exe`（GUI），互不覆盖。

---

## 10. 交给 CodeBuddy 的实现顺序

1. **先搭桥**：改 `attendance_system.h`（extern "C"）和 `attendance_system.c`（main 加 GUI_BUILD 保护），用 gcc 重新编译控制台版，确认原功能不受影响；
2. **放库**：把 easyX 的 include/lib64 放到 `lib/easyx/`，用最小 demo 验证 `g++` 能编译链接；
3. **写 gui_app**：窗口初始化、AppContext、消息循环、`gui_textOut`，先跑出一个空窗口；
4. **写 gui_widget**：先做按钮和输入框，用登录页做试验田，确认点击/输入/中文显示都正常；
5. **写 gui_page**：按 `登录 → 管理员主页 → 学生管理 → 考勤 → 查询 → 统计 → 预警 → 数据 → 改密 → 学生页` 顺序逐个页面实现，每完成一个页面就编译验证；
6. **收尾**：数据表与统计结果在 GUI 里的展示格式、toast 反馈、退出时保存数据、Makefile 与 VS Code 任务联调。

**给 CodeBuddy 的硬性约束**

- 不得修改 `attendance_system.c` 中任何 A 类业务函数的函数体；
- 不得在 GUI 代码中调用 B 类函数（尤其 `readString` 系列会阻塞）；
- 所有中文输出必须经 `gui_textOut`，不得直接 `outtextxy` UTF-8 字符串；
- 统计口径、课次格式、预警阈值沿用现有宏，不得另起一套。

---

## 11. 待确认问题

1. 控制台版与 GUI 版是否**长期并存**？本方案默认并存；若只保留 GUI 版，可进一步简化文件结构。
2. 窗口尺寸固定 1000×640 是否合适？出勤统计页数较多时可能需要更大窗口或滚动。
3. 是否需要"确认弹窗"（删除学生/记录时），还是只用底部 toast？前者更安全，后者实现更简单。
4. 中文编码转换是否采用本方案的 `gui_utf8ToGbk`（运行期转换），还是把数据文件统一改成 GBK 存储（一劳永逸但改动数据格式）？
5. 表格是否需要支持滚动条？班级人数超过一屏时，本方案的"滚动提示"可能不够用。
6. 是否需要打包 easyX 运行时库随程序分发？本方案假设开发机与运行机是同一台机器。

---

## 12. 小结

路线 A 的本质是**用 C++ 写一层"外壳"，把已经验证过的 C 业务层包起来**。只要守住三条线——业务函数体不动、B 类函数不调用、中文统一转换——移植风险就集中在"自绘控件"这一处，而它恰好是可以通过小步验证逐个攻克的。

下一步请确认第 11 节的问题（尤其是第 1、3 项），我再据此细化页面布局并生成 `gui_app.h` / `gui_widget.h` / `gui_page.h` 的代码骨架，交给 CodeBuddy 填充实现。
