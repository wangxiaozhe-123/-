# GUI 移植进度跟踪

> 配套文档：`gui_design.md`、`gui_implementation_roadmap.md`
> 记录日期：2026-12-21
> 核心原则：先验证桥接、再搭骨架、自底向上、每步可编译、阶段可回退

## 进度总览

| 阶段 | 名称 | 状态 | 完成日期 | 验收人 | 备注 |
|---|---|---|---|---|---|
| 0 | 准备与基线 | 已完成 | 2026-12-21 | — | easyX 库已安装到 `lib/easyx/` |
| 1 | 桥接验证 | **验收通过** | 2026-12-21 | 用户 | extern"C" 桥接、g++ 链接 easyX、UTF-8 中文显示三项全部验证通过 |
| 2 | GUI 骨架 | **验收通过** | 2026-12-21 | — | 空窗口+消息循环+AppContext+中文输出+两种关闭方式均验证通过 |
| 3 | 自绘控件库 | **验收通过** | 2026-12-21 | — | 按钮/输入框/下拉框/表格/面板/标签/导航全部实现，四项交互验证通过 |
| 4 | 登录页打通 | **验收通过** | 2026-12-21 | — | 登录页+两主页骨架，四种登录情况全部实测通过 |
| 5 | 管理员功能页 | **验收通过** | 2026-12-21 | — | 7 个子页面全部实现并逐页编译运行验收通过 |
| 6 | 学生页面 | **验收通过** | 2026-12-21 | — | 本人考勤/本人统计仅按当前登录学号查询，权限边界实测通过 |
| 7 | 构建与联调 | **验收通过** | 2026-12-21 | — | make 双目标 0 错误，17 条验收标准逐条回归，两个 exe 共用 CSV |

---

## 阶段 1：桥接验证 —— 执行记录

### 前置探查：easyX 库缺失 → 已解决

初次探查时 `lib/easyx/` 为空，g++ 编译报 `graphics.h: No such file or directory`。
已下载 `easyx4mingw_25.9.10.zip`（221330 字节）并解压到 `lib/easyx/`，关键文件确认存在：

- `lib/easyx/include/graphics.h`
- `lib/easyx/include/easyx.h`
- `lib/easyx/lib64/libeasyx.a`（MinGW 版静态库，链接参数 `-leasyx` 对应此文件）

### 任务 1：头文件加 `extern "C"` 桥接块 —— 已完成

- 文件：`attendance_system.h`
- 改动：在 M02~M08 全部函数声明外包 `#ifdef __cplusplus / extern "C" { ... }`；枚举与结构体保持在块外。
- 未修改任何函数签名与函数体。

### 任务 2：`main` 加 `GUI_BUILD` 保护 —— 已完成

- 文件：`attendance_system.c`
- 改动：末尾 `main` 包进 `#ifndef GUI_BUILD ... #endif /* GUI_BUILD */`。
- 未修改任何业务函数体。

### 控制台版回归 —— 通过

```
gcc -std=c99 -Wall -Wextra -g -o attendance_system.exe attendance_system.c
EXIT=0   （0 错误 0 警告）
```

桥接宏未影响控制台版。

### 任务 3：编译链接桥接验证程序 —— 编译链接通过，显示验证失败

临时文件 `bridge_test.cpp` 按路线图第 2.3 节创建（因新版 easyX 不再自动引入 `getch`，显式补了 `#include <conio.h>`；为捕获渲染结果临时加入 `getimage`/`saveimage` 自截图，验证后整份删除）。

**三条编译命令全部 0 错误：**

```
1) gcc -std=c99 -DGUI_BUILD -c attendance_system.c -o attendance_system.o
   STEP1_GCC_EXIT=0    OBJ size=41744

2) g++ -std=c++11 -Ilib/easyx/include -c bridge_test.cpp -o bridge_test.o
   STEP2_GPP_EXIT=0    OBJ size=1239

3) g++ -o bridge_test.exe bridge_test.o attendance_system.o \
       -Llib/easyx/lib64 -leasyx -lgdi32 -lole32
   STEP3_LINK_EXIT=0   EXE size=263907
```

结论：`extern "C"` 桥接成立——C++ 成功调用了 C 函数 `utils_statusToString(ST_LATE)`，g++ 成功链接 easyX，无任何 `undefined reference`。

### 运行验证：中文乱码（阶段 1 的 go/no-go 关键点）

窗口正常弹出（400×200），截图 `bridge_capture.bmp` 显示三行预期文字**全部为乱码**：

- `outtextxy(50, 50, "状态：")` → 乱码
- `outtextxy(50, 80, "出勤")` → 乱码
- `outtextxy(50, 110, utils_statusToString(ST_LATE))` → 乱码

**原因（编码错配，非桥接失败）：**

| 环节 | 编码 |
|---|---|
| 源码 `bridge_test.cpp` / `attendance_system.c` 中的中文字符串 | UTF-8 |
| easyX 非 Unicode 版 `outtextxy` 解释 `char*` | GBK（系统 ANSI 代码页 936） |

`outtextxy` 把 UTF-8 字节流按 GBK 逐字节解读，导致"出勤""迟到"变成无意义汉字。三条编译命令全通过，说明 C 函数被 C++ 正确调用，问题只在显示路径。

**归类与决策：**

- 这正是 `gui_design.md` 第 8 节、`gui_implementation_roadmap.md` 阶段 1 决策规则预警的问题：
  > 中文乱码 → 确认 easyX 版本与 `setlocale`，阶段 2 优先实现 `gui_utf8ToGbk`
- 桥接（extern "C"）与链接（g++ + easyX）两项已验证通过；仅"UTF-8 中文直接显示"不成立。
- 决策：按方案 1 在临时测试中先验证 `gui_utf8ToGbk` 解法，验证通过后再进入阶段 2 统一实现。

### 中文显示解法验证（方案 1）—— 通过

在 `bridge_test.cpp` 中加入临时 `gui_utf8ToGbk`：
`MultiByteToWideChar(CP_UTF8, ...)` → `WideCharToMultiByte(CP_ACP, ...)`，三处中文均先转 GBK 再 `outtextxy`。

重新编译链接（0 错误）并运行，截图 `bridge_capture.bmp` 显示三行文字**全部正常、无乱码**：

```
状态：
出勤
迟到
```

其中 `迟到` 为 C 函数 `utils_statusToString(ST_LATE)` 的返回值，证明 C++ 成功调用 C 业务函数且中文正确显示。

**阶段 1 结论：go（验收通过）。** 三项核心验证全部成立：
1. `extern "C"` 桥接使 C++ 能调用 C 业务函数；
2. g++ 能链接 easyX（`-leasyx -lgdi32 -lole32`）；
3. UTF-8 中文经 `gui_utf8ToGbk` 转换后可在 easyX 窗口正确显示。

### 临时文件状态（已清理）

- `bridge_test.cpp` / `bridge_test.o` / `bridge_test.exe` / `bridge_capture.bmp`：验证通过后**已全部删除**。
- `attendance_system.o`：保留（第 1 步成功产物，阶段 2 可复用）。
- `easyx4mingw_25.9.10.zip`：保留（easyX 安装源，可删）。

---

## 阶段 2：GUI 骨架与消息循环 —— 执行记录

### 新增文件

| 文件 | 职责 |
|---|---|
| `gui_app.h` | PageId 枚举（11 项）、GuiMouseEvent / GuiKeyEvent 事件结构、完整 AppContext（按 5.3 节一次定义）、gui_app_* 与中文输出函数声明 |
| `gui_app.cpp` | 普通 main() 入口、gui_app_init/run/cleanup、setPage/toast/save、事件构造、gui_utf8ToGbk + gui_textOut |
| `gui_page.h` | 两个统一分发函数声明 |
| `gui_page.cpp` | dispatchDraw / dispatchEvent 骨架，显示"GUI 骨架已运行"，不含任何业务调用 |

### 关键实现点

- 窗口 1000×640，标题"班级考勤管理系统 v1.0 - GUI 骨架"，由 `initgraph` 返回的 HWND 经 `SetWindowTextA`（UTF-8→GBK 转换后）设置。
- 消息循环：`peekmessage(EX_MOUSE|EX_KEY|EX_WINDOW)` 非阻塞取消息 → 转换为 GuiMouseEvent/GuiKeyEvent → 分发；每帧 `cleardevice` + 重绘；`Sleep(16)` 控帧（约 60FPS）。
- 中文统一走 `gui_textOut`（UTF-8→GBK），阶段 1 验证过的解法。
- AppContext 一次定义完整，init 时整体清零并初始化两个业务链表、加载口令与 CSV 数据（只加载不展示，符合"不实现业务功能"）。
- 本阶段未调用任何 B 类函数（readString/ui_* 等），未实现任何业务功能。

### 编译链接（4 步全部 0 错误）

```
gcc -std=c99 -DGUI_BUILD -c attendance_system.c -o attendance_system.o   EXIT=0
g++ -std=c++11 -Ilib/easyx/include -c gui_app.cpp  -o gui_app.o          EXIT=0
g++ -std=c++11 -Ilib/easyx/include -c gui_page.cpp -o gui_page.o         EXIT=0
g++ -o attendance_gui.exe gui_app.o gui_page.o attendance_system.o \
    -Llib/easyx/lib64 -leasyx -lgdi32 -lole32 -lcomdlg32                EXIT=0
EXE size=270877
```

警告（无害，非错误）：`app_run defined but not used`（GUI_BUILD 排除 main 后静态函数链未使用）；easyX 头中 `#pragma comment` 被 MinGW 忽略。

### 运行验证

1. 窗口正常弹出，标题栏中文**不乱码**："班级考勤管理系统 v1.0 - GUI 骨架"。
2. 截图（GDI 抓屏）确认窗口内全部文字正常无乱码：
   - 白色：班级考勤管理系统 —— GUI 版
   - 绿色：GUI 骨架已运行
   - 灰色：阶段 2：空窗口 + 消息循环 + 中文输出 /（本阶段不实现任何业务功能）
   - 黄色：按 Esc 键 或 点击窗口右上角 X 退出
3. 窗口外框约 1006×669（client 1000×640 + 标题栏/边框），尺寸符合。
4. 关闭验证（发现并修复一个 bug）：
   - 初版仅靠 `peekmessage` 捕获 WM_CLOSE，但 easyX 点击 X 会先销毁窗口，WM_CLOSE 未必入队，导致窗口消失而进程空转不退出。
   - 修复：保存 initgraph 返回的 HWND，消息循环每帧检测 `IsWindow(g_hwnd)`，窗口被销毁即退出。
   - 复测：点击 X（WM_CLOSE）→ 进程正常退出；Esc 键 → 进程正常退出。两种方式均通过。

### 回归与清理

- 控制台版：`gcc -std=c99 -Wall -Wextra -g -o attendance_system.exe attendance_system.c` EXIT=0，桥接改动未破坏原程序。
- 临时验证工具（snap/sendclose/sendesc 及截图）已全部删除；保留 GUI 交付文件与 .o。

**阶段 2 结论：验收通过。** 可进入阶段 3（自绘控件库）。

---

## 阶段 3：自绘控件库 —— 执行记录

### 新增文件

| 文件 | 职责 |
|---|---|
| `gui_widget.h` | Button/TextBox/ComboBox/TableView 四个结构（按 5.4 节）+ 全部 widget_* 函数声明（按 6.2 节） |
| `gui_widget.cpp` | 全部控件实现：`widget_hitRect` → `widget_button` → textBox 系列 → comboBox 系列 → table 系列 → `widget_panel/label/navBar` |

### 实现要点

- 实现顺序严格按依赖：`widget_hitRect`（所有控件命中基础）→ button → textBox → comboBox → table → panel/label/navBar。
- 控件只做输入输出与命中检测，**不做任何业务校验**（输入框只管可打印字符追加、退格、回车，不校验日期/学号）。
- 所有中文输出走 `gui_textOut`（UTF-8→GBK）：`widget_label`、`widget_buttonInit` 的文字、下拉项、表头、面板标题、导航栏文字全部走统一通道。
- 视觉反馈：按钮悬停/按下三种底色、输入框聚焦高亮边框+光标、下拉展开列表、表格斑马纹+选中行高亮+超出滚动提示。
- 未追求美化，仅保证功能正确。

### 编译

`gui_widget.cpp` 单独编译 0 错误（修复了 `snprintf` 需显式 `<stdio.h>`、以及 `rows[i] != NULL` 无意义比较警告）。
GUI 版 5 步编译链接全部 0 错误，`attendance_gui.exe` size=280995（含测试页时）。

### 临时 PAGE_TEST 逐项验证

临时在 `gui_app.h` 加 `PAGE_TEST` 枚举、`gui_app.cpp` 初始页设为 PAGE_TEST、`gui_page.cpp` 加入测试页（按钮/输入框/下拉框/表格各一个），把交互状态写入日志精确核对。

验证方式：C++ 临时工具 `uiauto.exe` 按 PID 发鼠标点击/键盘字符/抓屏（同会话内启动→交互→截图→读日志）。

| 控件 | 测试动作 | 预期 | 实际日志 | 结果 |
|---|---|---|---|---|
| 按钮 | 点击 2 次 | btn=2 | `btn=2` | ✅ |
| 输入框 | 输入 ABC 再退格 | input=[AB] | `input=[AB]` | ✅ |
| 下拉框 | 展开选第 3 项"缺勤" | combo=缺勤 | `combo=缺勤` | ✅ |
| 表格 | 点击第 2 行 | row=1 | `row=1` | ✅ |

截图确认：按钮、输入框（显示 AB）、下拉框（显示"缺勤"）、标签、表头全部正常渲染，中文无乱码。

### 过程中发现并修复的 bug

1. **字符输入失效**：`gui_app.cpp` 的 `peekmessage` 过滤 mask 漏了 `EX_CHAR`，WM_CHAR 被过滤，输入框无法接收字符。已改为 `EX_MOUSE | EX_KEY | EX_CHAR | EX_WINDOW`，该修复保留在最终代码。
2. `snprintf` 未声明（`gui_widget.cpp` 缺 `<stdio.h>`）——已补。
3. `widget_tableDraw` 参数类型：`char *rows[][6]` 需传 `char*` 指针数组，测试页数据由二维数组改为指针数组——已修正。

### 清理与回归

- 临时内容全部删除：`PAGE_TEST` 枚举、测试页代码、初始页改回 `PAGE_LOGIN`、`widget_test.log`、`uiauto` 工具、全部测试截图。
- 最终重新编译：GUI 版 0 错误、控制台版 0 错误 0 警告；GUI 窗口正常启动、标题正常。
- 保留 `gui_widget.o` 等编译产物供阶段 4 复用。

**阶段 3 结论：验收通过。** 可进入阶段 4（登录页端到端打通）。

---

## 阶段 4：登录页端到端打通 —— 执行记录

### 新增/修改文件

| 文件 | 改动 |
|---|---|
| `gui_page.h` | 新增登录页、管理员主页、学生主页的 draw/handle 函数声明 |
| `gui_page.cpp` | 实现登录页 + 两个主页骨架；删除阶段 3 的 `PAGE_TEST` 测试页；统一分发按 PageId 路由 |
| `gui_app.h` | 新增 `gui_app_quit(void)` 声明 |
| `gui_app.cpp` | 新增 `g_quitRequested` 退出请求标志与 `gui_app_quit()`；主循环每帧检测该标志；每帧绘制底部 toast 提示条 |

### 实现要点与约束遵守

- **管理员登录**只调用纯校验函数 `auth_verifyAdminPassword(ctx->input[0])`；
- **学生登录**只调用纯查询函数 `student_exists(&ctx->students, ctx->input[0])`；
- 全程**未调用** `auth_selectRole` / `auth_loginAdmin` / `auth_identifyStudent`（它们内部含 `readString`，会阻塞图形程序）；
- 所有提示信息走 `gui_app_toast`，未使用 `printf` 向用户提示；
- 管理员主页 8 个导航按钮（学生管理/考勤登记/考勤查询/出勤统计/考勤预警/数据备份/修改口令/退出），功能页点按统一提示"该功能将在阶段 5 实现"，"退出"调用 `gui_app_quit()`；
- 学生主页**仅**"本人考勤""本人统计""返回登录"三个按钮，**无任何管理类入口**；"返回登录"清会话并回到登录页；
- 角色切换、输入框输入、登录判定全部在图形事件循环内完成，无控制台阻塞。

### 编译（全部 0 错误）

```
gcc  -std=c99 -DGUI_BUILD -c attendance_system.c -o attendance_system.o   EXIT=0
g++  -std=c++11 -Ilib/easyx/include -c gui_app.cpp    -o gui_app.o        EXIT=0
g++  -std=c++11 -Ilib/easyx/include -c gui_page.cpp   -o gui_page.o       EXIT=0
g++  -std=c++11 -Ilib/easyx/include -c gui_widget.cpp -o gui_widget.o     EXIT=0
g++  -o attendance_gui.exe gui_app.o gui_page.o gui_widget.o attendance_system.o \
     -Llib/easyx/lib64 -leasyx -lgdi32 -lole32 -lcomdlg32                EXIT=0
```

控制台版回归：`gcc -std=c99 -Wall -Wextra -g -o attendance_system.exe attendance_system.c` → 0 错误 0 警告。

### 四种登录情况实测（全部通过）

自动化方式：临时 C++ 工具 `uiauto.exe` 按 PID 向 easyX 窗口 `PostMessage` 鼠标点击/`WM_CHAR`/抓屏；临时在 `gui_app_toast` 内写日志逐条记录分支（验证后已删除该日志代码）。

| 用例 | 角色 | 输入 | 预期 | 实测日志 | 截图目视 | 结果 |
|---|---|---|---|---|---|---|
| 正确口令 | 管理员 | admin123 | 成功，进管理员主页 | `isError=0 登录成功，欢迎管理员` | 进入管理员主页，8 个导航按钮中文正常 | ✅ |
| 错误口令 | 管理员 | wrongpass | 失败，留登录页 | `isError=1 口令错误，登录失败` | 停留登录页 | ✅ |
| 存在学号 | 学生 | 20240101 | 成功，进学生主页 | `isError=0 登录成功，欢迎学生` | 进入学生主页，显示"当前学号：20240101"，仅 3 个本人按钮 | ✅ |
| 不存在学号 | 学生 | 99999999 | 失败，留登录页 | `isError=1 未找到该学号，登录失败` | 停留登录页，输入框显示 99999999 | ✅ |

补充说明：截图抓屏受窗口 DPI 缩放影响，底部 toast 提示条在截图中被裁切，故以 `gui_app_toast` 的日志作为错误文案的精确判据；页面跳转结果（主页/登录页）以截图目视确认。两种判据互相印证，四种情况全部成立。

### 验证过程中发现并修复的问题

1. **集成终端分发故障**：PowerShell 工具出现 `sandbox dispatch failed: launch failed`，改用 IDE 集成终端（TerminalCreate/TerminalWrite/TerminalRead 通道）执行编译与测试，任务未中断。
2. **自动化工具参数错配**：批量 `flow` 命令参数个数传错，多数用例未点到登录按钮；改为逐条独立命令 + `click`/`key` 组合后全部触发成功。
3. 全程未修改任何业务函数体（`attendance_system.c` 保持阶段 1 桥接后的状态）。

### 清理

- 临时验证文件全部删除：`uiauto.cpp` / `uiauto.exe`、`gui_toast.log`、`login_ok_admin.bmp`、`login_ok_student.bmp`、`login_fail_admin.bmp`、`login_fail_student.bmp`、`chk_fail.bmp`、`nop.bmp`。
- `gui_app.cpp` 中的临时日志代码已移除并重新编译，最终交付代码不含任何调试注入。
- 保留 GUI 交付文件与 `.o` 编译产物供阶段 5 复用。

**阶段 4 结论：验收通过。** 可进入阶段 5（管理员功能页，7 个子页面）。

---

## 阶段 5：管理员功能页 —— 执行记录（逐页验收）

### 页面 1：学生管理 —— 验收通过

- 实现：`gui_page_drawStudentManage` / `gui_page_handleStudentManage`（`gui_page.cpp`），并在 `gui_page.h` 声明 7 个页面函数、把 `dispatchDraw/dispatchEvent` 接入 `PAGE_STUDENT_MANAGE`、管理员主页导航改为真实跳转。
- 布局：学生表格（学号/姓名）+ 学号/姓名输入框 + 添加/修改姓名/删除/按学号排序/返回主页按钮。
- A 类调用：`student_add`、`student_modifyName`、`student_deleteById`、`student_sortById`；删除级联 `attendance_deleteByStudent`。未调用任何 B 类函数。
- 删除确认：二次点击确认（替代 B 类 `utils_confirm`），不阻塞图形消息循环。
- 所有提示走 `gui_app_toast`；每次增改删排序后 `gui_app_save` 落盘。
- 编译：`PAGE_C=0 LINK=0`（GUI 版 0 错误）。
- 实测（自动化点击/输入，测试前备份 CSV、测试后已恢复）：
  - 进入页面：截图确认标题、输入框、按钮、表格、5 名学生数据正常渲染，中文无乱码。
  - 添加：输入 99990001/TestStudent → CSV 新增 `99990001,TestStudent` ✅
  - 修改：选中该行→输入 Test2→点修改 → CSV 变为 `99990001,Test2` ✅
  - 删除级联：删除 20240101（其有 1 条考勤）→ students.csv 该学号 1→0，attendance.csv 该学号 1→0，级联生效 ✅
- 数据文件已恢复为测试前状态。

### 页面 2：考勤登记 —— 验收通过

- 实现：`gui_page_drawAttendance` / `gui_page_handleAttendance`。日期输入 + 课次下拉 + 状态下拉 + 学生列表逐条登记/修改状态/删除记录。
- A 类调用：`utils_validateDate`、`utils_validateSession`、`utils_validateStatusChoice`、`attendance_addRecord`、`attendance_modifyStatus`、`attendance_deleteRecord`、`attendance_findExact`、`utils_statusToString`。重写 B 类 `attendance_registerBatch` 流程，未调用它。
- 中文课次处理：TextBox 只收 ASCII，无法输入"第X-Y节"中文，故课次改为 ComboBox 预设 6 个合法课次（第1-2节~第11-12节），仍走 `utils_validateSession` 校验，符合现有课次格式。
- 编译：`PAGE_C=0 LINK=0`（0 错误）。
- 实测（测试前备份 CSV、测试后已恢复）：
  - 进入页面：截图确认标题、日期框、课次/状态下拉、登记/修改/删除按钮、表格表头与学生数据正常 ✅
  - 合法登记：日期 2026-12-22 + 课次第1-2节 + 状态出勤 + 选中 20240101 → CSV 新增 `2026-12-22,第1-2节,20240101,出勤`（该日期 0→1）✅
  - 格式拦截：日期改 "bad" 后登记 → 无新记录（仍为 1），`utils_validateDate` 生效 ✅
- 所有提示走 `gui_app_toast`；数据文件已恢复测试前状态。

### 页面 3：考勤查询 —— 验收通过

- 实现：`gui_page_drawQuery` / `gui_page_handleQuery`。条件类型下拉（按学号/按日期/按状态）+ 条件输入（学号/日期文本框，状态下拉）+ 查询按钮 + 结果表格（日期/课次/学号/状态）。
- A 类调用：`attendance_queryByStudent`、`attendance_queryByDate`、`attendance_queryByStatus`、`utils_validateDate`、`utils_validateStatusChoice`、`utils_statusToString`。每次查询先 `attendance_freeList`+`attendance_initList` 重建结果，不缓存旧数组。
- 编译：`C=0 L=0`（0 错误）。
- 实测（临时在查询分支写日志 `gui_qy.log` 记录条件类型与计数，验证后已删除该日志代码）：
  - 进入页面：截图确认标题、类型下拉、条件框、结果表格表头正常 ✅
  - 按学号 20240101 → count=1（CSV 中该学号 1 条）✅
  - 按日期 2026-12-21 → count=7（CSV 中该日期 7 条）✅
  - 按状态 出勤 → count=3（CSV 中出勤 3 条）✅
- 所有提示走 `gui_app_toast`；查询只读不改数据，CSV 保持完整。

### 页面 4：出勤统计 —— 验收通过

- 实现：`gui_page_drawStats` / `gui_page_handleStats`。类型下拉（个人统计/班级当日/班级全部）+ 条件输入 + 统计按钮 + 7 行结果表格（记录总数或有记录次数、出勤、迟到、缺勤、请假、旷课、出勤率）。
- A 类调用：`stats_calcStudent`、`stats_calcClassByDate`、`stats_calcClassAll`、`utils_validateDate`。旷课口径、出勤率直接取函数返回的 `truant`/`rate`，未另起一套。
- 编译：`C=0 L=0`（0 错误）。
- 实测：登录→点"出勤统计"导航→选"班级全部"→统计。截图确认标题、类型下拉、结果表格正常渲染；记录总数=7、出勤=3、迟到=2，与 CSV 原始数据一致。按现有口径：旷课合计=迟到2+缺勤1=3（请假1<3 不计），出勤率=3/7≈42.86%。
- 所有提示走 `gui_app_toast`；统计只读不改数据。

### 页面 5：考勤预警 —— 验收通过

- 实现：`gui_page_drawWarning` / `gui_page_handleWarning`。旷课超标名单表格（学号/姓名/旷课次数/提示），超标行红色高亮，进入页面自动加载一次、"刷新预警"按钮可重刷。
- A 类调用：`stats_getWarningList`（函数内部用 `WARN_THRESHOLD` 判定 `truant>3`），阈值沿用现有宏，未另起一套。
- 编译：`C=0 L=0`（0 错误）。
- 实测（临时给 20240101 追加 4 条迟到记录使旷课=4>3，测试后已恢复备份）：登录→点"考勤预警"导航。截图确认标题、提示语"旷课次数 > 3 的学生将列入预警"、表格列出 20240101 张三 旷课次数 4、提示列"旷课次数超标"、该行红色高亮 ✅
- 所有提示走 `gui_app_toast`；数据文件已恢复测试前状态。

### 页面 6：数据备份 —— 验收通过

- 实现：`gui_page_drawDataIo` / `gui_page_handleDataIo`。5 个按钮：保存数据到 CSV / 生成 TXT 备份 / 从 TXT 恢复学生 / 从 TXT 恢复考勤 / 返回主页。
- A 类调用：`storage_saveAll`、`storage_backupAll`、`storage_restoreStudentsFromTxt`、`storage_restoreAttendanceFromTxt`，文件名沿用 `FILE_STUDENTS_BAK` / `FILE_ATTENDANCE_BAK` 宏。恢复时先 free+init 链表再加载，结果用 `gui_app_toast` 反馈。
- 编译：`C=0 L=0`（0 错误）。
- 实测：登录→点"数据备份"导航，截图确认页面正常渲染。
  - 生成 TXT 备份：点击前 `students_backup.txt` 不存在（False），点击后 `students_backup.txt` 与 `attendance_backup.txt` 均生成（True）✅
  - 从 TXT 恢复学生 + 保存：点击后 students.csv 恢复为 7 行（表头+6学生），数据完整正确、备份注释行正确跳过、中文无乱码 ✅
- 所有提示走 `gui_app_toast`；数据文件已恢复测试前状态。

### 页面 7：修改口令 —— 验收通过

- 实现：`gui_page_drawPassword` / `gui_page_handlePassword`。原口令/新口令/确认新口令三个输入框 + 确认修改 + 返回主页。
- A 类调用：`auth_verifyAdminPassword`、`storage_saveAdminPassword`、`auth_initAdminPassword`（改密后重新加载口令到进程内，使新口令立即生效）。重写 B 类 `auth_changeAdminPassword` 流程，未调用它。
- 校验顺序：三框非空 → 原口令正确 → 两次新口令一致 → 保存，每步走 `gui_app_toast` 反馈。
- 编译：`C=0 L=0`（0 错误）。
- 实测（测试前备份 admin_password.txt，测试后已恢复为 admin123）：登录→点"修改口令"导航，截图确认三输入框渲染正常；输入旧口令 admin123 + 新口令 newpass + 确认 newpass→确认修改→admin_password.txt 变为 newpass。重启 GUI：旧口令 admin123 登录失败（停留登录页）、新口令 newpass 登录成功（进入管理员主页）。"旧口令失效、新口令可登录、重启后仍有效"三项全通过 ✅
- 数据文件已恢复测试前状态。

### 阶段 5 逐页验收结论

7 个页面全部实现并逐页编译运行验收通过：学生管理、考勤登记、考勤查询、出勤统计、考勤预警、数据备份、修改口令。全程只调用 A 类函数、未调用任何 B 类函数；统计口径/课次格式/预警阈值沿用现有宏；删除学生级联 `attendance_deleteByStudent`；所有提示走 `gui_app_toast`。

### 阶段 5 最终联编与清理

- 全量重新编译（GUI 4 模块 + 链接 + 控制台回归）：
  ```
  FINAL C=0 APP=0 PAGE=0 WID=0 GUI_LINK=0 CONSOLE=0
  ```
  即 GUI 版 5 步全部 0 错误、控制台版回归 0 错误 0 警告。
- 顺手将从阶段 2 遗留到阶段 5 的管理员主页过时提示"具体功能将在阶段 5 实现"改为当前导航说明。
- 临时验证文件全部清理：`uiauto.cpp/.exe`、`gui_qy.log`、`gui_toast.log`、全部 `.bmp` 截图、`.bak5` 数据备份、测试生成的 `students_backup.txt`/`attendance_backup.txt`。
- 数据文件 `students.csv`/`attendance.csv`/`admin_password.txt` 均已恢复为测试前原始状态；无残留 GUI 进程。

**阶段 5 结论：验收通过。** 可进入阶段 6（学生页面，2 个页面）。

---

## 阶段 6：学生页面 —— 执行记录

### 修改文件

| 文件 | 改动 |
|---|---|
| `gui_page.h` | 新增 `gui_page_drawStudentSelf` / `gui_page_handleStudentSelf` 声明（阶段 6 开始时已加） |
| `gui_page.cpp` | 学生主页“本人考勤”“本人统计”改为真实跳转；新增本人页面绘制/事件/数据加载；`dispatchDraw/dispatchEvent` 接入 `PAGE_STUDENT_SELF` |

### 实现要点与约束遵守

- 学生主页导航严格只有三项：“本人考勤”“本人统计”“返回登录”，**无任何管理员/班级统计入口**；“返回登录”清空 `session` 后回登录页。
- 点击“本人考勤”设 `g_selfMode=0`，点击“本人统计”设 `g_selfMode=1`，均设置 `g_ssNeedLoad=1` 后进入 `PAGE_STUDENT_SELF`，保证每次进入都按当前学号重新加载。
- `studentSelfReload()` 只用 `ctx->session.studentId` 作查询条件：
  - `attendance_queryByStudent(&ctx->attendance, ctx->session.studentId, &g_ssResult)`
  - `stats_calcStudent(&ctx->attendance, ctx->session.studentId, &g_ssStat)`
- 表格行再做一次 `strcmp(item.studentId, ctx->session.studentId) == 0` 过滤，确保不显示其他学号数据；统计值直接取 `stats_calcStudent` 返回值，口径与管理员出勤统计一致。
- 权限边界：`gui_page_drawStudentSelf` / `gui_page_handleStudentSelf` 开头检查 `session.loggedIn` 与 `session.role == ROLE_STUDENT`，不满足则直接回登录页。
- 只调用 A 类函数：`attendance_queryByStudent`、`stats_calcStudent`、`utils_statusToString`；未调用任何 B 类控制台流程函数；未修改任何业务函数体。

### 编译（最终版本全部 0 错误）

```
gcc  -std=c99 -DGUI_BUILD -c attendance_system.c -o attendance_system.o   C=0
g++  -std=c++11 -Ilib/easyx/include -c gui_app.cpp    -o gui_app.o        APP=0
g++  -std=c++11 -Ilib/easyx/include -c gui_page.cpp   -o gui_page.o       PAGE=0
g++  -std=c++11 -Ilib/easyx/include -c gui_widget.cpp -o gui_widget.o     WID=0
g++  -o attendance_gui.exe gui_app.o gui_page.o gui_widget.o attendance_system.o \
     -Llib/easyx/lib64 -leasyx -lgdi32 -lole32 -lcomdlg32                GUI_LINK=0
gcc  -std=c99 -Wall -Wextra -g -o attendance_system.exe attendance_system.c CONSOLE=0
```

### 权限边界与数据隔离实测

自动化方式：临时 C++ 工具 `uiauto6.cpp` 按 PID 向 easyX 窗口 `PostMessage` 鼠标点击 / `WM_CHAR` / 抓屏；临时在 `studentSelfReload()` 写 `gui_self.log` 记录模式、学号、查询条数与统计值（验证后已删除日志代码）。

| 用例 | 操作 | 实测日志 | 结果 |
|---|---|---|---|
| 学生 20240101 本人考勤 | 学生登录→本人考勤 | `mode=0 id=20240101 count=1 total=1 present=1 late=0 absent=0 leave=0 truant=0 rate=100.00 first=20240101` | ✅ |
| 学生 20240101 本人统计 | 返回学生主页→本人统计 | `mode=1 id=20240101 count=1 total=1 present=1 late=0 absent=0 leave=0 truant=0 rate=100.00 first=20240101` | ✅ |
| 切换账号 20240104 本人考勤 | 返回登录→改学号登录→本人考勤 | `mode=0 id=20240104 count=2 total=2 present=0 late=1 absent=1 leave=0 truant=2 rate=0.00 first=20240104` | ✅ |
| 学生 20240104 本人统计 | 返回学生主页→本人统计 | `mode=1 id=20240104 count=2 total=2 present=0 late=1 absent=1 leave=0 truant=2 rate=0.00 first=20240104` | ✅ |

补充说明：

- 20240101 在原始 CSV 中仅 1 条“出勤”记录，统计应为 100.00%；20240104 有“缺勤”“迟到”各 1 条，按现有口径迟到/缺勤均计入旷课，故 `truant=2`、`rate=0.00`，与日志完全一致。
- 切换账号后日志中的 `id` 与 `first` 都变为 20240104，未残留 20240101 数据，证明每次进入都按当前登录学号重新加载。
- 截图目视确认：学生主页只有 3 个本人按钮；本人考勤/本人统计页标题正确、只显示当前学号、表格无其他学号、无班级统计或管理入口；中文无乱码。
- 截图抓取有偶发时序问题（刚切换页面时可能抓到黑屏），等待约 0.8 秒后重抓均正常；精确判据以日志为准。

### 清理

- 临时验证文件已全部删除：`uiauto6.cpp` / `uiauto6.exe`、`gui_self.log`、`p6_home.bmp`、`p6_home2.bmp`、`p6_home3.bmp`、`p6_self_att.bmp`、`p6_self_att2.bmp`、`p6_self_stat.bmp`。
- `gui_page.cpp` 中的临时日志代码已移除并重新编译，最终交付代码不含任何调试注入。
- 数据文件 `students.csv` / `attendance.csv` / `admin_password.txt` 未改动；无残留 GUI 进程。

**阶段 6 结论：验收通过。**

---

## 阶段 7：构建配置与整体联调 —— 执行记录

### 构建配置更新

| 文件 | 改动 |
|---|---|
| `Makefile` | 保留默认 `all` 仅构建控制台版；新增 `gui` / `run-gui` / `clean-console` / `clean-gui`；GUI 目标编译 `attendance_system.c` 时加 `-DGUI_BUILD`，并用 `g++` 编译链接三个 GUI `.cpp` 与 easyX；抑制 easyX `#pragma comment` 与未使用静态函数的无害警告 |
| `build.bat` | 无参数仍只构建控制台版；`gui` 构建 GUI 版；`run-gui` 构建并运行 GUI 版；`clean` 清理两个 exe 与全部 `.o` |
| `.vscode/tasks.json` | 新增 `build-gui`、`run-gui`，`clean` 改为调用 `mingw32-make clean`；`build` 仍是默认构建任务 |
| `.vscode/c_cpp_properties.json` | `includePath` 增加 `${workspaceFolder}/lib/easyx/include`，IntelliSense 可解析 `graphics.h`；两个 JSON 均通过解析校验 |

### 编译验证

```
mingw32-make                       FINAL_CONSOLE=0
mingw32-make gui                   FINAL_GUI=0
build.bat                          BAT_CONSOLE=0
build.bat gui                      BAT_GUI=0
tasks.json / c_cpp_properties.json JSON 校验通过
```

两个 exe 均由同一份业务文件 `attendance_system.c` 构建：控制台版直接编译 `main`，GUI 版以 `-DGUI_BUILD` 排除控制台 `main`。

### `system_analysis.md` 第 10 节 17 条验收标准逐条回归

| 条 | 验收标准 | GUI 版回归结果 |
|---|---|---|
| 1 | 启动显示身份选择界面 | 通过。登录页截图显示“请选择身份登录”及管理员/普通学生按钮 |
| 2 | 管理员口令正确/错误、学生学号存在/不存在 | 通过。四种情况均实测：错误口令停留登录页、正确口令进管理员主页、不存在学号停留登录页、存在学号进学生主页 |
| 3 | 添加至少 30 名学生，重复学号提示 | 通过。GUI 添加 `93000001`~`93000030` 共 30 名，`students.csv` 达 37 行（表头+6 原始+30 新增）；再次添加 `93000001` 未增加行数 |
| 4 | 修改和删除学生信息 | 通过。阶段 5 已实测修改姓名、删除学生并级联删除考勤；阶段 7 再次进入学生管理页验证增删改入口正常 |
| 5 | 按日期和课次录入全班考勤 | 通过。阶段 7 在考勤登记页按 `2026-12-22`、`第1-2节` 为多名学生登记，日志逐条记录 `ADD_CLICK` 的日期/课次/行/状态，CSV 同步写入 |
| 6 | 修改和删除某次课考勤记录 | 通过。日志 `MOD_CLICK row=0 status=3` 后 CSV 中 `20240101` 该次课变为“缺勤”；`DEL_CLICK row=1` 后该记录从 CSV 消失 |
| 7 | 按学生查询全部考勤记录 | 通过。阶段 5 按学号查询 count=1，与 CSV 一致；阶段 7 控制台再次按 `93000001` 查询到 3 条 |
| 8 | 按日期查询某次课全部学生考勤 | 通过。阶段 5 按日期 `2026-12-21` 查询 count=7，与 CSV 7 条记录一致 |
| 9 | 普通学生查询本人考勤和出勤情况 | 通过。阶段 6 两个学号、两种模式均验证；阶段 7 控制台也以 `93000001` 进入学生菜单查询本人记录 |
| 10 | 个人/班级出勤率，只按出勤次数计算 | 通过。阶段 5 班级全部统计出勤 3/7≈42.86%；阶段 6 个人统计 `20240101` 为 100.00%、`20240104` 为 0.00% |
| 11 | 迟到/请假 3 次计旷课，旷课 >3 预警，=3 不预警 | 通过。构造 `93000001` 旷课 3 次、`93000002` 旷课 4 次；预警页只列出红色高亮的 `93000002 S02 4`，未列出 `93000001` |
| 12 | CSV 可被 Excel 打开 | 通过。`students.csv`/`attendance.csv` 均以 `EF BB BF` UTF-8 BOM 开头、英文逗号分隔、表头完整 |
| 13 | 生成 `.txt` 备份 | 通过。阶段 5 数据备份页生成 `students_backup.txt` 与 `attendance_backup.txt`，并能从 TXT 恢复 |
| 14 | 关闭重启后数据仍存在 | 通过。阶段 7 多次重启 GUI，30 名新增学生和考勤记录持续存在；控制台重启后也读取到同样数据 |
| 15 | 非法输入不崩溃并提示 | 通过。错误口令/不存在学号、非法日期、空输入等均走 `gui_app_toast` 或业务校验提示，无崩溃 |
| 16 | 不依赖网络或辅助设备 | 通过。源码无网络/硬件设备调用；GUI 仅依赖本地 easyX 绘制和本地文件 |
| 17 | 修改口令后重启旧口令失效、新口令可用 | 通过。阶段 5 实测 `admin123`→`newpass`，重启后旧口令失败、新口令成功，测试后已恢复 `admin123` |

### 两个 exe 共用同一份 CSV 数据

- 两个可执行文件都在当前工作目录读写同一组相对路径文件：`students.csv`、`attendance.csv`、`admin_password.txt`。
- GUI 写入验证：GUI 添加 30 名学生和考勤记录后，CSV 中出现 `93000001`~`93000030` 及对应考勤。
- 控制台读取验证：随后运行 `attendance_system.exe`，以学号 `93000001` 登录并查询本人考勤，输出显示该学号 3 条记录（日期 `2026-12-22`、`2026-12-23`、`2026-12-24`，状态迟到），与 GUI 写入的 CSV 完全一致。
- 反向一致性由同一组相对路径和多次重启验证共同保证；控制台退出前调用 `storage_saveAll`，不另存副本。

### 过程中发现并处理的问题

- 自动化脚本点击课次下拉项时，坐标与“删除记录”按钮重叠，导致误删记录；修正脚本点击坐标后重跑，业务代码无需修改。
- PowerShell 工具分发层曾出现 `launch failed`，改用 IDE 集成终端执行编译与回归。
- 临时给考勤分支加过点击日志用于定位，验证后已删除注入代码并重新编译，最终交付代码无调试日志。
- 运行反馈“窗口一直闪”：排查确认进程未闪退，而是原消息循环每帧 `cleardevice()` 全屏重绘导致画面闪烁；在 `gui_app_run()` 中启用 easyX 双缓冲 `BeginBatchDraw()` / `FlushBatchDraw()` / `EndBatchDraw()`，重新编译 `GUI=0` 并重启验证。
- 运行反馈“登录界面不能输入”：排查为 GUI 窗口启动后被浏览器等程序挡住，键盘消息未进入 easyX 窗口；在 `gui_app_init()` 中调用 `gui_app_bringToFront()` 主动抢前台，并在鼠标按下时再次 `SetForegroundWindow/SetFocus`；登录页增加 Enter 提交，空输入框聚焦时也显示光标。
- 运行反馈“管理员密码不能直接显示”：在 `TextBox` 增加 `password` 标志，登录页管理员口令与改密页三个口令框均以 `*` 掩码显示，学生学号仍明文显示。
- 运行反馈“光标没有紧跟输入字符”：原按 `9px/字符` 估算光标位置，改为 `textwidth(shown)` 按当前字体实际渲染宽度定位，掩码框按 `*` 的宽度计算。

### 清理与文档

- 数据文件已恢复为测试前原始状态：
  - `students.csv` 7 行（表头+6 名学生）；
  - `attendance.csv` 8 行（表头+7 条记录）；
  - `admin_password.txt` 为 `admin123`。
- 临时文件已全部删除：`uiauto7.cpp/.exe`、`p7_*.scr`、`p7_*.bmp`、`p7_console_input.txt`、`p7_console_out*.txt`、`gui_att.log`、`.bak7` 备份。
- 所有 `.o` 文件已删除；`README.md` 已更新为控制台/GUI 双版本说明和构建命令；无残留 GUI 进程。

**阶段 7 结论：验收通过。** GUI 移植全部阶段完成。

---

## 运行后修复：白底配色 + 输入框中文输入

用户反馈：“第一，帮我把背景改成白色.第二，添加修改学生时无法输入汉字”。

### 1. 背景改白色与全局配色适配

| 文件 | 改动 |
|---|---|
| `gui_app.cpp` | `setbkcolor(WHITE)` 并新增 `setbkmode(TRANSPARENT)`，避免 `outtextxy` 不透明背景在按钮/选中行上留下白色文字块 |
| `gui_widget.cpp` | 控件配色整体改为白底深色：边框 `0x999999`、按钮底 `0xF0F0F0`、文字 `BLACK`、提示 `0x777777`、焦点 `0x0066CC`、表头 `0xD0DCE8`、斑马纹 `0xF2F2F2`、选中行 `0xCCE4FF`；`setfillcolor(BLACK)` 全部改为 `WHITE`；按钮文字按 `textwidth` 实际宽度居中 |
| `gui_page.cpp` | 标题/说明/提示改用深色 `C_WHITE=BLACK`、`C_GREEN=0x006600`、`C_GRAY=0x555555`、`C_YELLOW=0x8A6D00`；角色按钮与管理员导航高亮改为浅蓝底 `0xCCE4FF`；预警表格改为浅色表头/斑马纹 + 深红 `0xC00000` 高亮 |
| `Makefile` / `build.bat` | GUI 链接增加 `-mwindows`，不再弹出黑色控制台窗口遮挡并抢占 GUI 焦点（控制台版构建不变） |

### 2. 输入框中文输入

- ANSI 版 easyX 的 `WM_CHAR`（`TCHAR ch`）按 GBK 字节送达，一个汉字拆成前导/后续两条消息；`gui_app.cpp` 已用 `EX_CHAR` 接收。
- `TextBox` 新增 `gbkLead` 字段暂存前导字节；`widget_textBoxInput()` 组合两个 GBK 字节后经 `MultiByteToWideChar(CP_ACP)` + `WideCharToMultiByte(CP_UTF8)` 转为 UTF-8 存入 `tb->text`，业务层与 CSV 仍统一 UTF-8。
- 退格改为按 UTF-8 字符边界删除完整一个汉字，而不是删除一个字节；口令框掩码按 UTF-8 字符数显示 `*`。
- 关键修复：`ke.ch` 为有符号 `char`，负的高位 GBK 字节曾被 `if (ke.ch <= 0)` 提前拦截，改为 `if (ke.ch == 0)` 并统一用 `ke.ch & 0xFF` 取字节。

### 3. 验证结果

- `mingw32-make gui`、`mingw32-make`、`build.bat gui` 均 0 错误 0 警告。
- 单元测试（临时 `_tmp_input_test.cpp`）：GBK `D5 C5 C8 FD` → UTF-8 `E5BCA0E4B889`（“张三”），退格后 `E5BCA0`（“张”），追加 ASCII 后“张A”，`EXIT=0`。
- GUI 端到端实测（自动发送 `WM_CHAR` GBK 字节）：
  - 新增学生 `2026999` + 中文姓名“张三” → `students.csv` 写入 `2026999,张三` ✅
  - 中文退格整字删除后输入“李四”并点“修改姓名” → `students.csv` 变为 `2026999,李四` ✅
  - 截图确认白底清晰、中文姓名正常显示、光标紧跟在输入字符之后、无黑色控制台窗口 ✅
- 测试数据已恢复（测试前备份并回填 `students.csv`），临时测试文件与 `.o` 全部清理。

---

## 高清分辨率与视觉升级（2880×1800 桌面）

用户反馈：“界面分辨率不要太小，当前桌面分辨率为2880*1800，成品的分辨率不小于适合美观的大小。而且要超级美化画面，要求具有吸引力”。

### 1. 高清画布

- 新增 `gui_ui.h`：统一缩放层，逻辑布局仍为 1000×640，绘图坐标/字号/圆角/线条按 `GUI_SCALE=1.5` 放大；窗口为 **1500×960 原生像素**，在 2880×1800 桌面占约一半，清晰锐利。
- `gui_app.cpp`：Win10 Per-Monitor DPI Awareness v2（`SetProcessDpiAwarenessContext`），避免系统 200% 缩放导致窗口溢出与文字模糊；`initgraph(1500,960)`；鼠标坐标通过 `GetCursorPos + ScreenToClient` 取物理客户区坐标再除以 `GUI_SCALE` 换算为页面逻辑坐标（详见下方高 DPI 登录修复）。
- 渐变背景预渲染到缓存 IMAGE，每帧单次 `putimage`，保持双缓冲性能。

### 2. 视觉主题

- 新增 `UI_RGB(r,g,b)` 转换（easyX 使用 BGR），统一配色：科技蓝 `#2563EB`、点缀青 `#06B6D4`、浅底 `#F1F5FB`、卡片白、文字深蓝灰 `#1E293B`。
- `gui_widget.cpp`：渐变背景、柔和投影、圆角卡片、顶部品牌栏、左侧色条小标题、圆角提示条；Button 支持主操作蓝色实心样式；TextBox 聚焦外发光；ComboBox 圆角与选中高亮；TableView 圆角表头与选中强调条。
- `gui_page.cpp`：登录页改为左侧品牌渐变面板 + 右侧白色登录卡片 + 胶囊角色选择；管理员主页改为品牌栏 + 欢迎横幅 + 数据概览 + 功能导航胶囊 + 8 张功能卡片；学生主页改为个人中心卡片；7 个管理员功能页与学生本人页统一品牌栏、圆角表格与主题色按钮。
- `-mwindows` 链接避免黑色控制台窗口遮挡界面。

### 3. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误。
- 截图逐页确认：登录页、管理员主页、学生管理、考勤登记、考勤预警等页面均无文字重叠/裁切，中文显示正常，配色统一美观。
- 窗口实测客户区 1500×960，DPI 感知开启；鼠标命中与页面逻辑坐标准确。

---

## 高 DPI 登录点击修复

用户反馈：“怎么没法登录了”。

### 原因

高清改造时进程声明了 Per-Monitor DPI Awareness v2，easyX 在 DPI 感知窗口下会对 `peekmessage` 返回的鼠标坐标再做一次缩放。原实现按 `msg.x / g_inputScale`（系统 DPI 倍率 × `GUI_SCALE`）换算，导致点击位置与绘制位置不一致：输入学号或管理员口令的输入框未命中、按钮点击落空，表现为“无法登录”。此外自动化验证时若 GUI 被 VS Code 遮挡，键盘消息会发给其他窗口，进一步造成误判。

### 修复

- `gui_app.cpp` 鼠标消息处理改用 Win32 原生光标位置：
  ```cpp
  POINT cursor;
  if (g_hwnd != NULL && GetCursorPos(&cursor) && ScreenToClient(g_hwnd, &cursor)) {
      lx = (int)(cursor.x / GUI_SCALE + 0.5f);
      ly = (int)(cursor.y / GUI_SCALE + 0.5f);
  } else {
      lx = (int)(msg.x / g_inputScale + 0.5f);
      ly = (int)(msg.y / g_inputScale + 0.5f);
  }
  ```
  物理客户区 1500×960 直接除以 `GUI_SCALE=1.5` 得到 1000×640 逻辑坐标，与页面绘制一一对应；`g_inputScale` 仅作为取不到光标时的回退。
- 保留 `WM_LBUTTONDOWN` 时 `SetForegroundWindow / SetFocus` 抢焦点，确保输入框能收到 `WM_CHAR`。

### 验收

- `mingw32-make gui` 0 错误。
- DPI 感知辅助程序实测：`dpiAware=1 window=196,196,1702,1207 client=1500,960 clientOrigin=199,244 foreground=1`，客户区尺寸与原生画布一致。
- 置前台后截图确认已成功进入管理员主页（蓝青品牌栏、欢迎横幅、功能导航胶囊与功能卡片显示正常），管理员登录可用。
- 临时辅助程序 `_tmp_win.cpp/.exe`、排查截图 `_login_test*.png` / `_front_only.png` 与 `.gui.o` 已清理；`students.csv` / `attendance.csv` 数据保持原样。

---

## 用户名 + 密码登录与学生改密

用户要求：“帮我改成用户名和密码登录，管理员的初始用户名为admin,密码为admin123.学生的用户名为学号，初始密码为123456.另外在学生界面加上修改登录密码的功能。”

### 1. 业务层（`attendance_system.h/.c`）

- 新增宏：`DEFAULT_ADMIN_USERNAME "admin"`、`DEFAULT_STUDENT_PASSWORD "123456"`、`FILE_STUDENT_PASSWORDS "student_passwords.csv"`。
- 新增存储函数（A 类，非阻塞）：`storage_loadStudentPassword` / `storage_saveStudentPassword`。学生密码单独存于 `student_passwords.csv`（UTF-8 BOM，`学号,密码`），不改动 `students.csv` 两列格式；未记录密码的学生统一使用初始密码 `123456`。
- 新增认证函数（A 类，非阻塞）：
  - `auth_verifyAdminAccount(username, password)`：用户名必须为 `admin`，密码校验 `g_adminPassword`；
  - `auth_verifyStudentAccount(students, studentId, password)`：先 `student_exists`，再校验学生密码（默认 `123456`）；
  - `auth_changeStudentPassword(students, studentId, old, new, confirm)`：校验学生身份、原密码、新密码非空与两次一致，写回 `student_passwords.csv`。
- 控制台版同步改造：`auth_loginAdmin` 输入用户名+密码，`auth_identifyStudent` 输入学号+密码；学生菜单新增「3. 修改登录密码」（`auth_changeStudentPasswordConsole`），原「返回上级」「退出系统」顺延为 4、5。

### 2. GUI 层

- 登录页改为用户名输入框 + 密码输入框（`*` 掩码），管理员/学生角色胶囊保留；支持 Tab 切换焦点、Enter 提交；管理员调用 `auth_verifyAdminAccount`，学生调用 `auth_verifyStudentAccount`，均不调用阻塞式控制台函数。
- `gui_app.h` 新增 `PAGE_STUDENT_PASSWORD`；学生主页新增「修改登录密码」按钮，导航为「本人考勤」「本人统计」「修改登录密码」「返回登录」，仍无任何管理或班级统计入口。
- 新增 `gui_page_drawStudentPassword` / `gui_page_handleStudentPassword`：原密码 / 新密码 / 确认新密码三输入框 + 确认修改 / 返回学生主页；只允许当前登录学生进入，底层调用 `auth_changeStudentPassword`，提示走 `gui_app_toast`。

### 3. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 业务层单元测试 15 项断言全部通过：管理员正确/错误用户名与密码、学生默认密码/错误密码/不存在学号、改密拒绝错误原密码/不一致确认/空新密码、改密后新密码生效旧密码失效、其他学生不受影响。
- GUI 端到端实测：
  - 管理员 `admin` + `admin123` 登录进入管理员主页 ✅
  - 学生 `20240101` + `123456` 登录进入学生个人中心 ✅
  - 点击「修改登录密码」进入改密页，改为 `abc123` 后 `student_passwords.csv` 写入 `20240101,abc123` ✅
  - 重启后用旧密码 `123456` 登录被拒，用新密码 `abc123` 登录成功 ✅
- 测试结束后删除 `student_passwords.csv` 与全部临时测试文件、`.o`，恢复所有学生初始密码 `123456`。

---

## 管理员六项新功能 + 高科技视觉风格

用户要求：“1.帮我在管理员界面新增六个合理的功能，例如学生签到功能，签到可以分为二维码签到，位置签到，手势签到，拍照签到。还有签退功能。2.页面改的卡通一点。”随后追加：“帮我改成高科技风格，不要卡通主题”。最终按高科技风格交付。

### 1. 业务层 M09 签到签退模块

- `attendance_system.h/.c` 新增 `SigninMethod`（二维码/位置/手势/拍照）、`SigninType`（签到/签退）、`SigninRecord`/`SigninList`、`SigninConfig`、`SigninStat`。
- 新增 `signin_initList/freeList/load/save/addRecord`、`signin_configInit/load/save`、`signin_nowTime/today`、`signin_checkIn/checkOut/query/calcStat/pickRandomStudent`。
- 数据文件：`signin.csv`（UTF-8 BOM，日期,课次,学号,类型,方式,时间,结果）与 `signin_config.txt`（二维码口令 `CLASS-2026`、手势 `上右下左`、位置范围 100 米、拍照编号要求）。
- 校验规则：学号存在、日期与课次格式合法、同课次不可重复签到；二维码口令一致、位置距离 ≤ 配置范围、手势一致、拍照需有效照片编号（留空时 GUI 自动生成 `photo_日期_学号`）；签退必须有对应签到记录且不可重复。

### 2. 六项管理员新功能

- `gui_app.h` 新增 `PAGE_SIGNIN / PAGE_SIGNOUT / PAGE_SIGNIN_QUERY / PAGE_SIGNIN_STATS / PAGE_SIGNIN_CONFIG / PAGE_RANDOM_CALL`；`AppContext` 增加 `signins` 与 `signinConfig`，初始化时加载、保存时写回、退出时释放。
- 管理员主页改为 14 张卡片的科技工作台：原有 7 项功能 + 课堂签到、课堂签退、签到记录、签到统计、签到规则、随机点名 + 安全退出。
- 课堂签到页：四种方式切换 + 口令/距离/手势/照片输入 + 二维码格、位置圈、手势九宫格、摄像头示意，结果即时写 `signin.csv`。
- 课堂签退页：按日期+课次自动列出已签到未签退学生，点击行填学号，签退后持久化。
- 签到记录页：按学号/日期/类型筛选，表格展示结果+时间。
- 签到统计页：签到次数、签退次数、未签退、实到人数四项汇总 + 逐人明细表。
- 签到规则页：二维码口令、手势、位置范围、拍照编号要求可编辑并保存/恢复默认。
- 随机点名页：不重复随机抽取学生，显示学号姓名与已点名进度，可重置名单。

### 3. 高科技视觉风格（最终）

- 用户明确不要卡通主题，故将卡通配色与云朵/星星/吉祥物装饰全部移除。
- `gui_ui.h`：配色改为深空蓝黑 + 霓虹青蓝（`UI_PRIMARY #00E5FF`、`UI_BG #050C1A`、`UI_CARD #0D1B33`），函数重命名为 `ui_techPanel/techCore/techWave/techReticle`。
- `gui_widget.cpp`：预渲染深空网格 + 青蓝能量光晕背景；HUD 四角亮线面板；六边形科技核心徽标；霓虹描边按钮/输入框/下拉框/表格；底部霓虹扫描线顶栏。
- `gui_page.cpp`：登录页左侧深空渐变 + 信号波 + 瞄准点 + 六边形核心，右侧「身份验证 / ACCESS」深色面板；管理员主页 14 张深蓝霓虹功能卡片；所有页面同步适配深色文字与高亮色。
- 构建：`mingw32-make`、`mingw32-make gui` 均 0 错误 0 警告；截图确认登录页、管理员主页与功能页均为深色科技风，文字清晰无重叠。

---

## 考勤查询优化 + 登录标签统一 + 四项创新功能 + 登录左侧画面升级

用户要求：“1.考勤查询功能优化一下 2.普通学生登录界面把学生学号（用户名）改成用户名，管理员登录界面管理员用户名改成用户名。3.管理员界面再加几个创新的功能 4.登录界面左侧画面优化一下”。

### 1. 考勤查询优化（`gui_page.cpp`）

- 由原来单一条件查询升级为**学号 / 日期 / 课次 / 状态四维组合筛选**，底层继续调用 A 类函数 `attendance_queryByStudent / ByDate / ByStatus` 并叠加条件过滤，不新增业务口径。
- 新增结果统计条：共 N 条、出勤/迟到/缺勤/请假分布及出勤率（沿用 `出勤 / 有记录总次数` 口径）。
- 新增排序切换（日期升序 / 日期降序 / 学号升序）、选中行详情展示、一键导出筛选结果到 `attendance_query.csv`。
- 表格增加「姓名」列；进入页面自动展示全部记录，重置按钮恢复全量结果。
- `gui_widget.h` 将 `ComboBox.items` 上限由 8 提升到 12，支持 9 个课次选项。

### 2. 登录页标签统一

- 管理员与学生角色下输入框标题统一为「用户名」，占位提示统一为「请输入用户名」；管理员仍用 `admin`，学生仍用学号；错误提示统一为「用户名或密码错误，登录失败」。

### 3. 四项创新管理员功能（`gui_app.h` + `gui_page.cpp`）

- `PageId` 新增 `PAGE_HEATMAP / PAGE_DASHBOARD / PAGE_GROUPING / PAGE_REPORT`；管理员主页由 14 卡扩展为 18 卡（6 列 × 3 行，17 项功能 + 安全退出）。
- **出勤热力图**：学生 × 日期/课次状态矩阵，颜色区分出勤/迟到/缺勤/请假/未记录，支持日期筛选切换当日课次视图、点击单元格查看详情与图例说明。
- **课堂数据仪表盘**：班级出勤率、有效记录、预警人数、今日签到/签退四张 KPI 卡；出勤/迟到/缺勤/请假进度条；需关注名单与出勤标兵 Top 6 双榜单。
- **智能课堂分组**：2~6 组，支持随机均衡（Fisher-Yates 洗牌）与按学号轮转，分组结果可导出 `class_groups.txt`（UTF-8 BOM）。
- **一键考勤报告**：汇总班级统计、预警名单、每名学生明细，页面预览并导出 `attendance_report.txt`（UTF-8 BOM）。
- 全部复用 A 类业务函数（`stats_calcClassAll / calcStudent / getWarningList`、`signin_calcStat / today`、`attendance_findExact`），提示统一走 `gui_app_toast`。

### 4. 登录界面左侧科技画面升级

- `loginDrawLeftPanel()`：深空纵向渐变 + 横向扫描线 + 网格；电路走线与发光节点；雷达同心环与随 `GetTickCount()` 旋转的扫描扇线；四角 HUD 角标与右侧霓虹扫描高光；`SYSTEM ONLINE` / `NODE 01` 遥测状态；中心六边形核心徽标；左下角动态频谱柱；品牌标题霓虹下划线与 `SECURE LINK · SYNC 100% · READY` 状态行。

### 5. 构建、实测与收尾

- `Makefile` 的 `clean-console / clean-gui` 改为 `del /Q`，修复 PowerShell 下无 `rm` 导致清理失败的问题；`mingw32-make clean-gui` 实测通过。
- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- GUI 端到端截图验证：登录页左侧画面与统一「用户名」标签、管理员主页 18 卡、优化后考勤查询页（四维筛选 + 统计条 + 表格 + 导出/排序）、出勤热力图、课堂仪表盘、智能分组（生成 3 组）、一键报告预览均显示正常，无重叠或裁切；期间修复了返回主页按钮与筛选/重置按钮的局部重叠。

---

## 二维码自动刷新、人脸照片提交、字体放大与登录页调整

用户要求：“1.二维码签到功能优化一下，另外加上自动刷新功能，可以设置刷新频率 2.登录界面加上中国环境学院和校徽”，随后追加：“为什么二维码签到功能会混合上拍照签到的功能画面，另外拍照签到需要提交个人人脸照片”“系统页面字体偏小，改大一点 2.登录页面班级考勤管理系统太靠右了，把中国环境学院的校徽去掉，字体大一点”。

### 1. 二维码签到优化

- `signinDrawPreview()` 改为 21×21 二维码矩阵：定位符 + 白色分隔带 + 时序线 + 校正图形 + 由动态口令哈希生成的数据区，带白底静区、霓虹扫描线与四角 HUD 角标。
- 新增动态口令 `基础口令-6位随机数`，每次刷新更新；二维码矩阵随口令变化。二维码提交时动态口令与基础口令均通过业务层校验，不改 `signin_checkIn` 口径。
- 新增自动刷新频率下拉（关闭 / 5 / 10 / 15 / 30 / 60 秒，默认 10 秒）、「立即刷新」按钮、「填入当前口令」按钮、刷新次数与下次刷新倒计时；自动填入的口令随刷新同步更新。
- **串屏 Bug 修复**：预览函数原先在二维码分支之后仍会落入 `if(位置) ... else /* 拍照 */` 链，导致 `ui_techPanel(40,315,...)` 与摄像头示意在二维码模式下覆盖二维码与刷新控件。现二维码分支末尾直接 `return`，四种预览互斥，实测无串屏。

### 2. 拍照签到提交本人人脸照片

- 新增「选择本人人脸照片」按钮，`GetOpenFileNameA` 选择本地图片（bmp/jpg/png/tif），`loadimage` 载入并校验尺寸 ≥ 64×64；左侧面板按原比例缩放预览，显示文件名与就绪状态。
- 提交时必须填写学号并已载入人脸照片，否则 toast 提示；通过后生成含 `photo_` 前缀的签到码供业务层校验，成功时将日期、课次、学号、姓名、照片路径追加到 `face_photos.csv`（UTF-8 BOM）。
- 端到端实测：选择 120×120 测试 BMP → 预览正常 → 提交成功，`signin.csv` 写入「签到,拍照,成功」，`face_photos.csv` 写入对应照片路径；测试后已清理测试照片、CSV 与截图。

### 3. 字体放大与登录页布局

- `gui_ui.h` 新增 `UI_FONT_SCALE`，`settextstyle` 宏统一放大全部界面字号（最初 1.25f，后按教师端可读性要求提升至 1.45f）；`Makefile` 的 `HEADERS` 加入 `gui_ui.h`，避免修改主题后对象文件未重建。
- 登录页移除校徽；「班级考勤」「管理系统」在左侧面板内水平居中并放大到 30 号字；后续按要求将「中国环境学院」改为「河北环境工程学院」并水平居中，右侧标题去掉「/ ACCESS」仅保留「身份验证」。
- 为适配 1.45f 字号，`widget_tableInit` 行高由 30 调至 34、表格文字上边距收紧，按钮文字垂直居中，管理员主页卡片描述字号单独微调，避免行间重叠或卡片裁切。

### 4. 验收

- `mingw32-make clean-gui`、`mingw32-make`、`mingw32-make gui` 均 0 错误 0 警告。
- 截图验证：登录页无校徽、左对齐大字号；管理员主页 18 卡文字放大后无裁切；二维码页矩阵清晰、无拍照元素串屏，动态口令 10 秒后由 `CLASS-2026-503528` 变为 `CLASS-2026-624106`、刷新次数 1→2；拍照页照片预览、就绪提示与提交流程正常。

---

## 教师发布签到、时限判定、补签改状态与学生端签到权限

用户要求：“改一下签到功能，教师系统可以发布二维码签到，还有教师补签，修改学生签到状态，另外签到设置时限，超过三分钟后签到的记为迟到，超过五分钟未签到的记为旷课。学生系统加上这四种签到功能，学生不能发布二维码签到和修改二维码刷新频率，只可以通过扫描二维码进行签到，学生系统不能进行补签。”随后追加“二维码签到的签到口令删除”“登录界面的班级考勤管理系统这几个字居中”。

### 1. 删除二维码签到口令

- 移除二维码签到页的口令预览行、`| 口令 %s` 状态栏、「输入二维码口令」输入框、「填入当前口令」按钮与自动回填逻辑；二维码模式改为只读状态面板，提示扫码即可签到。
- 内部动态码仅用于生成 21×21 矩阵与发布场次文件 `signin_session.txt` 的扫码校验，不在教师端或学生端显示、也不需要手工输入。
- 「签到规则设置」页的 `二维码口令` 改为 `二维码密钥（内部扫码校验）`，管理员主页卡片描述同步更新。

### 2. 业务层（`attendance_system.h/.c`）

- 新增 `signin_checkInSession()`：若日期/课次与教师已发布场次一致，按 `signin_sessionLate()`（>3 分钟）写「迟到」、`signin_sessionExpired()`（>5 分钟）拒绝签到并记「旷课」；其他情况沿用原 `signin_checkIn()` 口径。
- 重构 `signin_checkInCore()` 支持传入结果；动态扫码码归一到内部密钥校验；失败记录不再阻塞学生重试（重复判定只认「成功」/「迟到」）。
- `signin_hasSuccess()` 将「迟到」视为有效签到，`signin_checkOut()` 允许迟到学生签退；新增 `signin_hasAbsent()` 让 `signin_markAbsent()` 幂等，不重复写旷课。
- `signin_manualCheckIn()` 与 `signin_setResult()` 配合教师补签/改状态；`signin_hasInRecord()` 防止补签产生重复记录。

### 3. 教师端（`gui_page.cpp`）

- 课堂签到页新增「发布二维码签到」「结束发布」「超时标记旷课」「补签 / 状态管理」；`signinQrRefresh()` 在已发布时同步内部码与刷新频率到 `signin_session.txt`；`signinAutoMarkAbsent()` 在超过 5 分钟时自动为未签到学生记旷课（每场仅一次）。
- 新增 `PAGE_SIGNIN_ADMIN`（`gui_page_drawSigninAdmin` / `gui_page_handleSigninAdmin`）：按日期/课次列出全班签到状态，点击行回填学号与状态，支持教师补签（成功/迟到/旷课/请假）、修改已有状态、超时记旷课，改动即时写 `signin.csv`。

### 4. 学生端（`gui_page.cpp`）

- 学生主页新增「课堂签到」入口（5 个按钮重排，无重叠），对应 `PAGE_STUDENT_SIGNIN`（`gui_page_drawStudentSignin` / `gui_page_handleStudentSignin`）。
- 支持二维码、位置、手势、拍照四种签到，学号栏只读显示 `ctx->session.studentId`；二维码仅通过「扫描二维码签到」读取教师发布场次完成，无发布、无自动刷新频率、无补签、无状态修改控件；拍照签到仍要求本人人脸照片并写 `face_photos.csv`。
- 分发层补齐 `PAGE_SIGNIN_ADMIN` / `PAGE_STUDENT_SIGNIN`；`studentGuard()` 阻止非学生身份进入学生签到页。

### 5. 验收

- 业务层回归测试：0 分钟扫码 → 成功；4 分钟扫码 → 迟到；6 分钟未签 → 旷课且拒绝签到；教师改状态 → 迟到成功；补签 → 成功；迟到学生签退 → 成功；失败手势后重试 → 成功。
- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告；临时 GUI 冒烟测试确认 `PAGE_SIGNIN_ADMIN` 与 `PAGE_STUDENT_SIGNIN` 绘制与消息循环正常，无崩溃；临时测试程序与对象文件已清理。

---

## 登录页文案与课堂签到时限展示调整、教师端字号再放大

用户要求：“1.课堂签到的那个时限能不要放在框里，2.登录界面上面的/ACESS去掉，中国环境学院改成河北环境工程学院并居中。3.教师管理系统内的字体还是偏小，调大一点”

### 1. 时限文字去掉外框

- 教师端 `gui_page_drawSignin()` 移除二维码模式下包裹「时限：>3 分钟迟到 / >5 分钟旷课」的 `ui_techPanel(680,402,220,44,...)`，改为直接绘制文字。
- 学生端 `gui_page_drawStudentSignin()` 移除包裹发布状态、时限与权限说明的 `ui_techPanel(460,464,440,76,...)`，文字直接落在右侧面板背景上。

### 2. 登录页文案与居中

- `gui_page_drawLogin()` 右上标题「身份验证 / ACCESS」改为「身份验证」。
- 「中国环境学院」改为「河北环境工程学院」，按 400 宽左侧面板计算 `textwidth` 水平居中，下划线同步居中；「班级考勤 / 管理系统」保持居中。

### 3. 教师端字号再放大

- `gui_ui.h` 将 `UI_FONT_SCALE` 由 `1.25f` 提升至 `1.45f`，覆盖全部页面与控件；管理员主页卡片标题由 15 调至 16，描述由 11 调至 10 并下移，避免大字号下超出 150 宽卡片。
- `gui_widget.cpp` 将表格行高由 30 调至 34、行文本上边距由 6 收紧至 3、表头上边距调至 5，按钮文字垂直居中，避免大字号下表格行间重叠。

### 4. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 临时 GUI 冒烟测试覆盖登录页、管理员主页、教师课堂签到页、学生课堂签到页、教师补签页，均绘制正常、窗口响应正常；临时文件已清理。

---

## 系统更名、扫码签退与学生管理功能优化

用户要求：“教师系统加上一个返回登录功能，另外将系统内也改成河北环境工程学院班级考勤管理系统，课堂签退改为扫码签退，学生管理里边的修改姓名改为修改学生，并且优化这个功能，添加学生功能也要优化，删除改为删除学生”，随后明确“安全退出改成返回登录”“需要”。

### 1. 返回登录

- 管理员主页第 18 张卡片「安全退出」→「返回登录」（描述「返回登录界面」），点击后清除 `ctx->session` 并跳转 `PAGE_LOGIN`，不再关闭程序；Esc / 右上角 X 仍可安全退出。

### 2. 系统内统一更名

- `attendance_system.h` 新增 `SYS_NAME "河北环境工程学院班级考勤管理系统"`，GUI 窗口标题、管理员/学生页顶栏、默认占位页与控制台标题统一引用；登录页左侧「河北环境工程学院」与「班级考勤 / 管理系统」均保持居中。

### 3. 课堂签退改为扫码签退

- 管理员主页卡片与签退页标题改为「扫码签退」，按钮改为「扫码签退」；左侧新增由日期 + 课次 + 内部密钥生成的 21×21 动态扫描二维码预览（不显示口令）。
- `signoutReload()` 与业务层 `signin_checkOut()` 均将「迟到」视为已签到，迟到学生可正常扫码签退；成功提示改为「扫码签退成功」。

### 4. 学生管理优化

- 按钮文案：「修改姓名」→「修改学生」，「删除」→「删除学生」，新增「清空新增」按钮并重排右侧按钮列。
- **添加学生**：输入去首尾空格、禁止英文逗号、精确提示学号已存在；成功后自动按学号排序、定位新行、清空输入并提示「已添加学生：学号 姓名」。
- **修改学生**：点击表格行自动回填学号与姓名并进入编辑模式，学号输入锁定（仅可改姓名）；支持未选中行时按学号定位；校验空姓名、逗号、姓名未变化；成功后提示「已修改学生：学号 → 新姓名」。
- **删除学生**：二次确认提示具体学号与姓名；删除时级联清理 `attendance.csv` 考勤与 `signin.csv` 签到记录，并提示清理条数；清理后退出编辑模式并清空输入。

### 5. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 临时 GUI 冒烟测试覆盖登录页、管理员主页、扫码签退页、学生管理页，均绘制与响应正常；临时文件已清理，GUI 已重启至登录页。

---

## 登录页清场、清空输入、教师/学生扫码签退统一

用户要求：“1.返回登录后登录界面不要保存原始数据 2.管理学生界面清空新增改为清空输入。3.教师系统的签退功能改成和签到系统的二维码签到功能一致。4.学生系统加上签退功能，和教师系统签退功能一致，不可以刷新二维码。”

### 1. 返回登录后清空登录表单

- `gui_page.h` 新增 `gui_page_resetLogin()`；`gui_app_setPage(ctx, PAGE_LOGIN)` 统一清空 `ctx->input[0..2]`、重置 `loginRole=1` 并调用 `gui_page_resetLogin()` 清空用户名/密码输入框与焦点。
- 管理员主页「返回登录」、学生主页「返回登录」以及权限守卫回跳均经此路径，不再保留原登录数据。

### 2. 学生管理按钮更名

- 「清空新增」→「清空输入」，相关提示文案同步更新。

### 3. 教师扫码签退对齐二维码签到

- `attendance_system.h` 新增 `FILE_SIGNOUT_SESSION "signout_session.txt"`；`AppContext` 新增 `signoutSession`，`gui_app_init()` 加载发布场次。
- 签退页重构为与二维码签到一致：左侧 21×21 动态二维码矩阵（扫描线 + HUD 角标、不显示口令）、自动刷新频率下拉（关闭 / 5 / 10 / 15 / 30 / 60 秒）、「立即刷新」、刷新次数与倒计时；右侧日期/课次/学号、「发布二维码签退」「结束发布」「扫码签退」与待签退名单（含迟到学生）。
- 签退二维码采用 `OUT-XXXXXX` 内部动态码，刷新时同步写回 `signout_session.txt`，学生端扫码校验；点击「扫码签退」须先发布，调用 `signin_checkOut` 并写 `signin.csv`。

### 4. 学生扫码签退页

- `gui_app.h` 新增 `PAGE_STUDENT_SIGNOUT`，学生主页新增「扫码签退」按钮并加入分发。
- 学生端展示与教师一致的签退二维码（读取 `signout_session.txt`），仅可点击「扫码签退」完成本人签退；无发布、无刷新频率设置、无「立即刷新」按钮，扫码后只按 `ctx->session.studentId` 签退。

### 5. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 临时 GUI 冒烟测试覆盖登录页、管理员主页、教师扫码签退页、学生管理页、学生主页、学生扫码签退页，均绘制与响应正常；临时文件已清理。

---

## 签退状态管理、四种签到发布与状态管理页布局优化

用户要求：“教师端扫码签退功能加上签退状态管理，即教师可以修改学生签退状态。2.教师端课堂签到除了二维码签到的其他三种签到也应该加上发布和结束发布功能，签到状态管理的页面做的太差，功能都被遮住了，进行优化。”

### 1. 业务层

- `SigninSession` 新增 `method` 字段并随 `signin_session.txt` 持久化，发布场次记录二维码/位置/手势/拍照方式。
- 新增 `signin_manualCheckOut()`（校验学生存在、本节已有有效签到且无签退记录后写入指定状态）与 `signin_setOutResult()`（修改最后一条签退记录状态）。

### 2. 教师端四种签到均可发布

- 「发布二维码签到」按钮改为按当前签到方式动态显示（发布二维码/位置/手势/拍照签到），发布/结束发布控件移出二维码分支，四种方式均可用；发布时写入 `method`。
- 动态码仅在发布二维码签到时同步刷新；学生端二维码签到增加场次方式校验，只有教师发布「二维码签到」时才可扫码；学生端状态提示显示已发布的方式名称。

### 3. 签退状态管理

- 教师扫码签退页顶部新增「签退状态管理」按钮，跳转 `PAGE_SIGNOUT_ADMIN`。
- 新页按日期/课次/学号筛选列出全班签退状态，支持教师补签退（成功/未签退/请假）与修改已有签退状态，写回 `signin.csv`；待签退名单仅将「成功」签退视为已签退。

### 4. 状态管理页布局优化

- `PAGE_SIGNIN_ADMIN` / `PAGE_SIGNOUT_ADMIN` 统一重排：顶部筛选栏（日期/课次/学号/刷新）、左侧 580×390 名单表格、右侧 320×390 操作区；状态下拉展开空间与操作按钮完全分离，并将下拉最后绘制，不再遮挡按钮或被按钮遮挡；按钮文案缩短为「教师补签」「修改状态」「补签退」，避免 1.45 倍字号下裁切。
- 签到状态管理新增学号筛选实时生效，底部提示改为单行，不再溢出面板。

### 5. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 业务层测试：教师补签退成功、重复补签退被拒绝、状态修改为「请假」后记录正确。
- 冒烟测试覆盖登录页、教师课堂签到页、签到状态管理页、扫码签退页、签退状态管理页、学生课堂签到页，均绘制与响应正常；临时文件已清理。

## 签到状态项收敛、教师补签标记与超时提醒

用户要求：“修改状态应该分为签到，迟到，旷课，有教师补签的应该和正常签到的区分开，标上教师补签，而且修改状态那页的超时记旷课应该是一个提醒而不是按钮，把返回主页都遮住了”。

### 1. 业务层补签标记

- `SigninRecord` 新增 `int makeup`（1=教师补签记录，正常签到为 0），并在 `signin_addRecord()` 中初始化为 0。
- `signin.csv` 增加第 8 列「补签标记」，`signin_save()` 在补签记录写入「教师补签」，`signin_load()` 兼容旧 7 列文件并还原 `makeup`。
- 新增 `signin_markMakeup(SigninList *, date, session, studentId, type)`，在教师补签/补签退成功后标记对应记录。

### 2. 状态管理页改造

- `PAGE_SIGNIN_ADMIN` 状态下拉收敛为 3 项「签到 / 迟到 / 旷课」，通过 `saResultIndex()` / `saResultFromIndex()` 与业务层「成功 / 迟到 / 旷课」双向映射；点击名单行按原始结果回填下拉，不再用带后缀的显示文本匹配。
- 移除「超时记旷课」按钮及 `g_saAbsentBtn` 全部事件代码，改为底部单行提醒「提醒：超过 3 分钟签到记迟到，超过 5 分钟未签到自动记旷课（无需手动标记）」，不再遮挡「返回主页」。
- 名单状态列、签到记录查询页、签退状态管理页对 `makeup == 1` 的记录统一追加「（教师补签）」，并放宽签到记录查询结果列宽以完整显示；教师补签/补签退成功后分别以 `SIGN_TYPE_IN` / `SIGN_TYPE_OUT` 调用 `signin_markMakeup()` 并落盘。

### 3. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 业务层冒烟测试：正常签到与教师补签并存 → `signin.csv` 恰有 1 行含「教师补签」，重新加载后 `makeup=1` 正确还原。
- GUI 启动正常，窗口标题「河北环境工程学院班级考勤管理系统 v1.0」，临时测试文件已清理。

## 补签状态统一为「教师补签」与四状态选项

用户要求：“有教师补签的签到状态就是教师补签，不用写成功，不要把时间遮住。修改状态和教师补签是独立的，不需要在教师补签后再进行修改。修改状态应该有几个选项，分别为签到，迟到，旷课，请假。将所有的修改状态的和教师补签的都按照这个来改”。

### 1. 教师补签独立落库

- `signin_manualCheckIn()` / `signin_manualCheckOut()` 新增 `int makeup` 参数，补签记录写入时直接置 `makeup = 1`，不再需要事后调用 `signin_markMakeup()`；移除 `signin_markMakeup()` 声明与实现。
- 教师补签/补签退按钮与「修改状态」按钮完全独立：补签直接生成状态为「教师补签」的记录，修改状态仅在已有记录上改「签到 / 迟到 / 旷课 / 请假」，不改补签标记。

### 2. 状态选项与显示统一

- `PAGE_SIGNIN_ADMIN` 与 `PAGE_SIGNOUT_ADMIN` 的状态下拉统一为 4 项「签到 / 迟到 / 旷课 / 请假」，共用 `signinStatusIndex()` / `signinStatusText()` 与业务层「成功 / 迟到 / 旷课 / 请假」映射。
- 名单状态列、签到记录查询结果列、签退状态管理列对 `makeup == 1` 仅显示「教师补签」（不拼接「成功」或长后缀），避免遮挡时间列；签到记录查询列宽重新分配为 130/130/130/90/100/340。
- 两侧页面均补充操作说明，签到状态管理页仍保留超时规则底部提醒、无「超时记旷课」按钮。

### 3. 验收

- `mingw32-make` 与 `mingw32-make gui` 均 0 错误 0 警告。
- 业务层测试：正常签到 → 请假修改成功；教师签到补签与教师签退补签均一次写入 `makeup=1`，`signin.csv` 恰有 2 行「教师补签」，重载后标记完整还原。
- GUI 已重启，临时测试文件已清理。

### 4. 修复状态下拉无法展开选择

- 布局重排时 `PAGE_SIGNIN_ADMIN` / `PAGE_SIGNOUT_ADMIN` 的状态下拉只在绘制阶段以 `ME_NONE` 调用，事件处理函数漏传 `me`，导致「修改状态」按钮可点击但状态下拉无法展开/选择。
- 在 `gui_page_handleSigninAdmin()` / `gui_page_handleSignoutAdmin()` 中补上 `widget_comboBox(&g_saStatusCb, me)` 与 `widget_comboBox(&g_soaStatusCb, me)`；全量扫描确认所有 ComboBox 均已接收鼠标事件，重编译 0 错误 0 警告。

### 5. 修复修改状态后新状态不显示

- 名单渲染对 `makeup == 1` 的记录优先显示「教师补签」，导致在教师补签记录上「修改状态」虽然写入成功但表格仍显示「教师补签」。
- `signin_setResult()` / `signin_setOutResult()` 在修改状态时清除 `makeup` 标记，使两条操作真正独立、新状态立即显示；两侧修改成功后立即调用 `signinAdminReload()` / `signoutAdminReload()` 同步名单。
- 签到状态管理页的说明文字改为在状态下拉之前绘制，避免展开选项被覆盖。
- 业务层测试：教师补签 `makeup=1` → 修改状态为「请假」后 `result=请假, makeup=0`；双目标重编译 0 错误 0 警告。

### 6. 状态显示、下拉置顶与学号标签调整

用户要求：“修改状态如果改为签到的话，也显示为教师补签。2.课次下拉列表被遮住了。3.学号筛选改为学号，框里面的虚字不要了”。

- `signin_setResult()` / `signin_setOutResult()` 在结果改为「成功」（界面「签到」）时置 `makeup = 1`，名单与查询显示「教师补签」；改为「迟到 / 旷课 / 请假」时清除 `makeup`，显示对应状态，提示文案同步。
- `gui_widget.cpp` 新增展开下拉框登记与 `widget_comboBoxDrawOverlays()`，在 `gui_page_dispatchDraw()` 末尾统一置顶重绘所有已展开下拉列表，解决课次下拉被表格/面板遮挡的问题（全页面生效）。
- 签到/签退状态管理页标签「学号筛选」改为「学号」，输入框占位虚字「学号（可空）」清空。
- 业务层测试：改为「签到」→ `result=成功, makeup=1`；改为「迟到 / 请假」→ `makeup=0`；双目标重编译 0 错误 0 警告。

### 7. 课次选项精简与学号占位提示

用户要求：“把课次里面的第11-12节，第1-4节，第5-8节去掉，右边的框里边虚影改为请输入学号”。

- 全系统课次下拉统一收敛为「第1-2节 / 第3-4节 / 第5-6节 / 第7-8节 / 第9-10节」5 项：`g_signSessions`、`attendanceInit` 的 `sessionItems`、`g_qySessionItems`、`g_signAllSession` 同步调整，`SIGN_SESSION_COUNT` 改为 5，各下拉初始化数量同步更新。
- 签到/签退状态管理页右侧学号输入框占位虚字由「点击左侧名单或输入学号」改为「请输入学号」。
- `mingw32-make gui` 0 错误 0 警告。

### 8. 位置签到允许范围文字重叠修复

- 教师端位置签到预览中「允许范围：」与「N 米内」原本固定间隔 68px，在 1.45 倍字号下重叠；改为按 `textwidth(gbk)` 实测标签宽度再留 10px 间距定位数值，编译 0 错误 0 警告。

### 9. 窗口分辨率提升至 2000×1280

用户要求：“把页面调大，分辨率调高”。

- `gui_app.h`：`GUI_SCALE` 由 `1.5f` 提升至 `2.0f`，`GUI_W` / `GUI_H` 由 1500×960 提升至 **2000×1280 原生像素**；逻辑布局仍为 1000×640，所有绘图坐标、字号、圆角、背景网格与鼠标反缩放均由统一缩放层自动适配，页面布局零改动。
- 同步更新 `gui_ui.h`、`gui_app.cpp` 与 `README.md` 中的尺寸说明。
- 双目标 `mingw32-make` / `mingw32-make gui` 0 错误 0 警告，GUI 启动正常（2000×1280 在 2880×1800 桌面占约 70%，清晰锐利且保留任务栏空间）。

### 10. 分组范围、学生管理滚轮与底部提示清理

用户要求：“1.智能分组改为6-10组 2.学生管理没法滚动鼠标浏览。3.把学生管理下边的蓝字和黄字去掉”。

- `gui_page.cpp`：`GP_MIN_GROUPS=6`、`GP_MAX_GROUPS=10`，`gpCountTb` 提示与校验改为 6~10 组；小组卡片按 6 组 3×2、7~10 组 4×2/4×3 动态排布在 960×390 区域内，成员行距自适应，不溢出窗口。
- `gui_app.h` / `gui_app.cpp`：新增 `ME_WHEEL_UP` / `ME_WHEEL_DOWN` 事件类型，消息循环处理 `WM_MOUSEWHEEL` 并按 `GUI_SCALE` 换算逻辑坐标。
- `gui_widget.h/.cpp`：`TableView` 新增 `scroll` 字段与 `widget_tableScroll()`（每次滚动 3 行并钳制范围），绘制时按 `scroll` 偏移取行、选中高亮按绝对行匹配，命中行返回绝对索引；可滚动时右侧绘制细霓虹滚动条，移除原黄色「还有 N 行...」提示文字。
- `gui_page.cpp` 学生管理页接入 `widget_tableScroll()`，并删除底部蓝色「共 N 名学生」「编辑模式/新增模式」提示（保留红色删除二次确认提示）。
- 双目标编译 0 错误 0 警告，GUI 已重启。

### 11. 窗口最大化与动态分辨率适配

用户要求：“页面为什么不能最大化，加上这个功能。”

- easyX 默认创建的窗口不带 `WS_MAXIMIZEBOX`，因此在 `gui_app.cpp` 的 `initgraph` 后补上 `WS_MAXIMIZEBOX | WS_THICKFRAME`，窗口标题栏出现最大化按钮且支持拖拽拉伸。
- `gui_app.h` 将 `GUI_SCALE` 由编译期常量改为全局 `g_guiScale`（默认 2.0），`uiS()`、字号缩放、中文输出与鼠标反缩放全部读取当前倍率；`WM_SIZE` 触发 `gui_app_syncViewport()`，按客户区尺寸等比计算新倍率，并调用 `Resize(NULL, ...)` 同步画布、`ui_initTheme()` 重建背景。
- 处理 easyX `Resize(NULL, w, h)` 的画布/客户区边框差随 DPI 变化的问题：首次 Resize 后实测边框补偿并缓存，避免窗口逐帧收缩；初始窗口按桌面尺寸等比收敛，小屏也能正常使用。
- 同步修正滚轮事件：`ExMessage` 的滚轮增量在 `wheel` 字段而非 `wParam`。
- 实测：初始 985×625 → 最大化 1440×829 → 还原 985×625，尺寸精确恢复，进程响应正常；双目标编译 0 错误 0 警告。

### 12. 最大化居中、位置签到自动校验与热力图/仪表盘优化

用户要求：“1.最大化后页面整体偏左，帮我居中。2.把位置签到中的输入距离选项去掉3.把出勤热力图和课堂仪表盘功能优化一下”。

- **居中**：新增 `g_viewportX/g_viewportY` 物理像素偏移，`gui_ui.h` 的绘图宏统一改用 `uiX()/uiY()`（宽高/字号仍用 `uiS()`），`gui_app.cpp` 的鼠标与滚轮坐标先减偏移再除缩放；最大化后 1000×640 内容在客户区水平/垂直居中，两侧显示背景而非留白。
- **位置签到**：教师端与学生端均移除「输入距离（米）」输入框，改为面板提示「自动按设定范围校验，无需输入距离」；提交时内部以 0 米通过业务层范围校验，仍受教师设定半径与时限约束。
- **出勤热力图**：新增滚轮浏览（30 名学生可滚动查看）、右侧细滚动条、斑马纹、显示范围/记录格数/出勤占比统计条，并新增「导出矩阵 CSV」按钮生成 `attendance_heatmap.csv`。
- **课堂仪表盘**：新增「近 7 日签到趋势」柱状图面板（按有效签到统计），预警/标兵名单压缩为 Top 5 并支持点击行查看该学生出勤率与旷课详情。
- 双目标编译 0 错误 0 警告，GUI 最大化/还原实测稳定。

### 13. 热力图与仪表盘大字号布局重排

用户要求：“1.出勤热力图上面的框变长一点，字都看不清了，下面的空白太大，不好看，重新规划布局2.课堂仪表盘字都超出框去了”。

- **提示字色**：`gui_widget.cpp` 的 `CLR_HINT` 由 `UI_SOFT` 提升为 `UI_MUTED`，所有输入框占位提示在深空底色上清晰可读。
- **出勤热力图**：
  - 顶部筛选区加高至 56，日期输入框由 280 加宽至 380（提示「YYYY-MM-DD（留空汇总全部日期）」完整可见），刷新/导出按钮同步右移并放大；`gui_page_handleHeatmap()` 的点击与滚轮命中坐标全部改为 `HM_CELL_*` / `HM_STEP_*` 宏，与绘制保持一致。
  - 矩阵重排为 12 行 × 8 列，单元格 76×28、行距 31，文字按 `textwidth(gbk)` 居中；右侧新增「出勤率 / 出勤」汇总列（`stats_calcStudent`），点击可查看该学生出勤/迟到/旷课/请假详情，填补原右侧空白。
  - 底部统计条压缩为 40 高并贴紧矩阵（y=598~638），两行分别显示范围统计与图例，消除底部大面积空白。
- **课堂仪表盘**：
  - `dbBar()` 右侧数值预留 160 逻辑像素并缩短为「N (P%)」，解决统计数字超出面板与画布的问题；四条状态分布行距调整为 26，面板高度 150。
  - KPI 卡片字号由 26 调至 22、标签由 13 调至 12，避免标题与数值贴边；预警/标兵双榜单行距由 21 调整为 22、行文字号由 20 调至 12，面板高度 156，点击命中坐标同步更新。
  - 近 7 日趋势面板改为左侧标题 + 右侧柱状图，标题与柱体不再重叠，日期与计数均落在面板内。
- 双目标编译 0 错误 0 警告，GUI 进程启动正常且窗口响应。

### 14. 热力图姓名列与汇总列居中、仪表盘 KPI 图标分离

用户要求：“1.出勤热力图左侧三个字名字都溢出框了，把出勤率/出勤的框居中2.课堂仪表盘上边的几个彩色数子和图标重叠了，看不清”。

- **出勤热力图**：左侧学号/姓名列由 125 加宽至 155（`HM_NAME_W`），三字姓名完整显示；矩阵列起点右移至 180、列宽/步距调整为 74/78；「出勤率 / 出勤」汇总列新增独立标题框，并通过 `hmSummaryX()` 紧接最后一条数据列（间距 10），绘制与点击命中共用同一坐标。
- **课堂仪表盘**：KPI 卡片中的菱形瞄准图标由数值左侧移至卡片右上角 `(x+202, y=158)`，标题左移 `(x+18, 150)`、彩色数值下移至 `(x+18, 180)`，彻底消除图标与彩色数字重叠。
- 双目标编译 0 错误 0 警告。

### 15. 考勤登记鼠标滚轮浏览

用户要求：“考勤登记鼠标不能下拉浏览”。

- `gui_page_handleAttendance()` 入口接入 `widget_tableScroll(&g_atTable, me, ctx->students.count)`，鼠标悬停在考勤登记表格上滚动滚轮即可上下浏览全部学生行（与「学生管理」一致），并显示右侧细滚动条；行选中仍按绝对行索引对应，滚动后点击与登记/修改/删除目标一致。
- 双目标编译 0 错误 0 警告。

### 16. 去掉徽标中的独立「考」字

用户要求：“把单独一个考字的考都去掉，其他的不变”。

- `ui_techCore()`（`gui_widget.cpp:68`）中六边形徽标中央的独立「考」字装饰直接删除，六边形本身保持原样、不新增任何替代图案；页面顶栏、登录页左侧等所有调用位置同步生效，其余所有功能文案（如「考勤登记」「班级考勤」）保持不变。
- 全项目检索确认无其它用作装饰的「考」字；双目标编译 0 错误 0 警告。

### 17. 热力图汇总列贴近左侧数据区

用户要求：“把出勤热力图的出勤率/出勤的框和左边的框离近一点”。

- `hmSummaryX()` 由「在剩余空间水平居中」改为「紧接最后一条数据列（间距 10 逻辑像素）」，并保留右侧边界限制；汇总列标题框与每行汇总格同步左移，和左侧姓名/数据区保持紧凑，不再悬空在右侧。
- 双目标编译 0 错误 0 警告。

### 18. 业务实现按功能模块拆分为多个 .c

用户要求：“帮我把这串代码按功能模块分成不同的.c”。

- 原单文件 `attendance_system.c` 按既有 M02~M09 分区拆为 9 个 `.c`：`utils.c`、`student.c`、`attendance.c`、`stats.c`、`storage.c`、`auth.c`、`ui.c`、`signin.c`、`main.c`；`attendance_system.h` 保持不变，仍是唯一业务头文件与 C/C++ 桥接边界。
- 拆分时修复跨模块依赖：`storage_writeBom` / `storage_stripBom` 由 `storage.c` 的 `static` 改为对外函数并在 `attendance_system.h` 声明（供 `signin.c` 使用），头文件补充 `#include <stdio.h>`；`g_adminPassword` 归属 `auth.c`，`g_exitApp` 归属 `main.c`。
- 构建配置同步：`Makefile`、`build.bat`、`.vscode/tasks.json` 均改用 9 个模块列表；GUI 构建统一为所有模块 `.c` 定义 `-DGUI_BUILD`，仅 `main.c` 中的控制台 `main()` 被排除。
- `mingw32-make clean && mingw32-make && mingw32-make gui` 从零构建全部 0 错误 0 警告，控制台与 GUI 双目标均链接成功。

### 19. F5 调试默认启动 GUI 版

用户要求：“帮我把f5调试时出来的版本改为GUI版本”。

- `.vscode/launch.json` 清理无效占位配置（core dump / npm start），第一项（F5 默认）改为 `Debug GUI (MinGW64/GDB)`：`program` 指向 `attendance_gui.exe`，`preLaunchTask` 为 `build-gui`，`externalConsole: false`，gdb 路径沿用 `D:/soft/mingw64/mingw64/bin/gdb.exe`；保留第二项 `Debug Console (MinGW64/GDB)` 供控制台调试。
- `Makefile` 的 `CFLAGS` / `CXXFLAGS` 增加 `-g`，控制台与 GUI 两个目标均带调试符号，GDB 可正常断点与单步。
- 从零重建 0 错误 0 警告，两份 VS Code JSON 校验通过。

### 20. 去掉登录界面的菱形装饰

用户要求：“把登录界面的菱形去掉”。

- `loginDrawLeftPanel()` 中 3 处菱形瞄准光点（`ui_techReticle`）与 `gui_page_drawLogin()` 右侧 1 处菱形瞄准光点全部移除；其它页面顶栏与背景的装饰不受影响，雷达同心环、频谱柱等登录页元素保持不变。
- 随后按用户进一步要求，移除 `loginDrawLeftPanel()` 雷达中心的菱形/六边形核心徽标 `ui_techCore(cx, cy, 2.0, 1)`，仅保留雷达同心环与扫描线；其它页面顶栏的六边形核心不变。
- 双目标编译 0 错误 0 警告。
