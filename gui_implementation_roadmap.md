# 班级考勤管理系统 GUI 版 —— 实现路线图

> 文档状态：v0.1
> 配套文档：`gui_design.md`（文件结构与函数扩展方案）、`function_partition.md`（业务层函数定义）
> 执行方：CodeBuddy（编码）；用户负责每阶段验收确认
> 核心原则：**先验证桥接、再搭骨架、自底向上、每步可编译、阶段可回退**

---

## 0. 路线总览

### 0.1 三条铁律

1. **阶段 1 是 go / no-go 决策点**：只有"最小桥接程序"编译链接运行成功，才继续往下做；失败则回头调整路线，不带着不确定性写界面。
2. **每个阶段结束时程序都必须能编译运行**：不累积"编译不过"的代码，出问题立刻定位在当前阶段。
3. **业务函数体一行不改**：所有改动仅限头文件加桥接宏、`.c` 末尾 main 加条件编译，以及新建 GUI 文件。

### 0.2 阶段一览

| 阶段 | 名称 | 核心产出 | 关键验证 | 风险 |
|---|---|---|---|---|
| 0 | 准备与基线 | easyX 库就位、控制台版回归 | 原程序照常运行 | 低 |
| 1 | **桥接验证** | 最小 C++ 程序调用 C 业务函数 | 编译链接运行 + 中文显示 | **高（决策点）** |
| 2 | GUI 骨架 | 空窗口 + 消息循环 + AppContext | 窗口出现、可关闭、不卡死 | 中 |
| 3 | 自绘控件库 | 按钮/输入框/下拉框/表格 | 点击有反应、输入可编辑 | 中 |
| 4 | 登录页打通 | 登录 → 管理员主页 | 口令/学号两种登录均通过 | 中 |
| 5 | 管理员功能页 | 7 个功能页面 | 增删改查+统计预警全流程 | 中 |
| 6 | 学生页面 | 2 个页面 | 只看本人数据 | 低 |
| 7 | 构建与联调 | Makefile/VS Code 配置、回归 | 两套程序均可构建运行 | 低 |

### 0.3 阶段依赖

```text
阶段0 ──> 阶段1 ──> 阶段2 ──> 阶段3 ──> 阶段4 ──> 阶段5 ──> 阶段6 ──> 阶段7
            │
            └─ go/no-go：失败则暂停，重新评估路线
```

阶段 5 内部按页面逐个推进，每页独立可验：

```text
学生管理 ──> 考勤登记 ──> 考勤查询 ──> 出勤统计 ──> 考勤预警 ──> 数据备份 ──> 修改口令
```

---

## 1. 阶段 0：准备与基线确认

### 目标
建立可回退的起点，确认控制台版在当前环境仍然正常，把 easyX 库放到位。

### 任务清单
1. **备份现有工程**：将 `attendance_system.c`、`attendance_system.h`、`students.csv`、`attendance.csv`、`admin_password.txt` 复制到 `backup_console\` 目录，作为回退基线。
2. **控制台版回归**：执行 `gcc -std=c99 -Wall -Wextra -o attendance_system.exe attendance_system.c`，运行并确认登录、查询、统计可用，记录当前行为作为后续对照。
3. **放置 easyX 库**：
   - 下载 `easyx4mingw_25.9.10.zip`（来源：`https://easyx.cn/download/easyx4mingw_25.9.10.zip`）；
   - 解压后把 `include\` 与 `lib64\` 放到 `D:\IOT-pro\lib\easyx\` 下；
   - 目录结构应为 `lib\easyx\include\graphics.h`、`lib\easyx\lib64\easyx.lib`。
4. **记录基线**：在 `gui_progress.md` 中记录每个阶段的完成状态（待办 / 进行中 / 已完成 / 验收通过）。

### 验收标准
- [ ] `backup_console\` 中存在全部 5 个备份文件；
- [ ] 控制台版编译 0 错误；
- [ ] `lib\easyx\include\graphics.h` 与 `lib\easyx\lib64\easyx.lib` 存在；
- [ ] `gui_progress.md` 已创建。

### 交付物
`backup_console\`、`lib\easyx\`、`gui_progress.md`

---

## 2. 阶段 1：桥接验证（go / no-go 决策点）

### 目标
用最小的代码证明三件事：`extern "C"` 能让 C++ 调用 C 业务函数、g++ 能链接 easyX、UTF-8 中文能正确显示。这三件事任一失败，后续界面代码都建立在流沙上。

### 任务清单
1. **改头文件**：在 `attendance_system.h` 的全部函数声明外包一层：
   ```c
   #ifdef __cplusplus
   extern "C" {
   #endif
   /* M02 ~ M08 函数声明 */
   #ifdef __cplusplus
   }
   #endif
   ```
2. **排除控制台 main**：在 `attendance_system.c` 末尾把 `main` 包进 `#ifndef GUI_BUILD ... #endif`。
3. **写验证程序** `bridge_test.cpp`（临时文件，验证通过后删除）：
   ```cpp
   #include <graphics.h>
   #include "attendance_system.h"

   int main() {
       initgraph(400, 200);
       AttendanceStatus s = ST_LATE;
       const char *text = utils_statusToString(s);   /* C 业务函数 */
       outtextxy(50, 50, "状态：");
       outtextxy(50, 80, "出勤");                     /* 先测字面量中文 */
       outtextxy(50, 110, text);
       getch();
       closegraph();
       return 0;
   }
   ```
4. **编译链接**：
   ```bash
   gcc -std=c99 -DGUI_BUILD -c attendance_system.c -o attendance_system.o
   g++ -std=c++11 -Ilib/easyx/include -c bridge_test.cpp -o bridge_test.o
   g++ -o bridge_test.exe bridge_test.o attendance_system.o -Llib/easyx/lib64 -leasyx -lgdi32 -lole32
   ```
5. **运行验证**：窗口出现，显示"状态：迟到"（C 函数返回值正确、中文不乱码）。

### 验收标准
- [ ] 三条编译命令全部 0 错误；
- [ ] 窗口正常显示并能关闭；
- [ ] 屏幕上出现"迟到"二字（证明 C 函数被 C++ 成功调用）；
- [ ] 中文无乱码（证明 easyX 中文显示路径可行）。

### 决策规则
- **全部通过** → 删除 `bridge_test.cpp/.o/.exe`，进入阶段 2；
- **链接报 undefined reference** → 检查 `extern "C"` 是否写对、链接器是否用了 g++；
- **中文乱码** → 确认 easyX 版本与 `setlocale`，阶段 2 优先实现 `gui_utf8ToGbk`；
- **无法解决** → 暂停，向用户报告，重新评估是否改用其他方案（不要硬往下写）。

### 交付物
修改后的 `attendance_system.h`、`attendance_system.c`；验证记录（写入 `gui_progress.md`）

---

## 3. 阶段 2：GUI 骨架与消息循环

### 目标
搭出能运行的空窗口和消息循环，建立 `AppContext` 全局状态，实现中文统一输出函数。此时没有任何业务功能，只有一个"活着"的窗口。

### 任务清单
1. **创建 `gui_app.h`**：定义 `PageId` 枚举、`GuiMouseEvent`/`GuiKeyEvent` 事件结构、`AppContext` 结构，声明 `gui_app_*` 全部函数。
2. **创建 `gui_app.cpp`**：
   - `main()` 入口：初始化 → 运行 → 清理；
   - `gui_app_init`：创建 1000×640 窗口、调 `auth_initAdminPassword` + `storage_loadAll`、初始化上下文；
   - `gui_app_run`：消息循环，把 easyX 消息转换为自定义事件，按 `Ctrl+F5` 之类不冲突的键退出，加 `Sleep(16)` 控帧；
   - `gui_app_cleanup`：释放两个链表、关窗口；
   - `gui_textOut` + `gui_utf8ToGbk`：中文统一输出；
   - `gui_app_setPage` / `gui_app_toast` / `gui_app_save` 先写空实现或简单实现。
3. **创建 `gui_page.h/.cpp` 骨架**：只写 `gui_page_dispatchDraw` 和 `gui_page_dispatchEvent` 两个分发函数，内部先画一句"GUI 骨架已运行"。
4. **编译运行**：确认窗口出现、中文标题正常、可以正常关闭（不会卡死或崩溃）。

### 验收标准
- [ ] 窗口尺寸 1000×640，标题为中文且不乱码；
- [ ] 窗口可正常关闭，进程退出；
- [ ] 任务管理器中 CPU 占用不持续 100%（`Sleep` 生效）；
- [ ] `storage_loadAll` 被调用，控制台版的数据能被读到（可用调试输出验证）。

### 注意事项
- 本阶段**用普通 `main()` 而非 `wWinMain`**，保留控制台窗口便于看调试信息；
- `AppContext` 结构一次定义完整（按 `gui_design.md` 第 5.3 节），后续阶段只填充不重构，避免反复改动。

### 交付物
`gui_app.h/.cpp`、`gui_page.h/.cpp`（骨架）

---

## 4. 阶段 3：自绘控件库

### 目标
做出一套可复用的自绘控件，这是整个 GUI 版工作量最大、也最容易出细节问题的部分。控件做好后，11 个页面都只是"拼积木"。

### 任务清单
1. **创建 `gui_widget.h`**：定义 `Button`、`TextBox`、`ComboBox`、`TableView` 四个结构和全部 `widget_*` 函数声明。
2. **按依赖顺序实现 `gui_widget.cpp`**：
   - `widget_hitRect`（命中检测，所有控件的基础）→ `widget_buttonInit` / `widget_button`（按钮）；
   - `widget_textBoxInit` / `widget_textBoxDraw` / `widget_textBoxInput` / `widget_textBoxClear`（输入框）；
   - `widget_comboBoxInit` / `widget_comboBox` / `widget_comboBoxText`（下拉框）；
   - `widget_tableInit` / `widget_tableDraw` / `widget_tableHitRow`（表格）；
   - `widget_panel` / `widget_label` / `widget_navBar`（装饰与导航）。
3. **建临时测试页**：在 `gui_page.cpp` 里加一个 `PAGE_TEST`，放 1 个按钮、1 个输入框、1 个下拉框、1 个 3 行表格。
4. **逐项验证**：点按钮有反馈、输入框可输入删除、下拉框可展开选择、表格行可选中。

### 验收标准
- [ ] 按钮点击有视觉反馈且返回点击结果；
- [ ] 输入框支持英文、数字、退格，中文输入法输入需实测（若不支持则记录并说明）；
- [ ] 下拉框能展开并选中项，`widget_comboBoxText` 返回正确文字；
- [ ] 表格能显示多行数据，点击能返回正确行号；
- [ ] 所有中文经 `gui_textOut` 输出，无乱码。

### 注意事项
- **不追求美化**：第一版控件只要"能看、能点、能输入"，配色和圆角等美化放到最后；
- 控件函数**不做业务校验**（例如日期格式），只负责输入输出，校验交给页面层调 `utils_*`；
- 表格行数超过可视区时先显示"还有 N 行"提示，滚动条留到阶段 7 视情况处理。

### 交付物
`gui_widget.h/.cpp`；测试页验证记录

---

## 5. 阶段 4：登录页端到端打通

### 目标
把"登录"这条链路完整跑通，验证 GUI 与业务层的身份识别能正确协作。这是第一个真正的业务页面。

### 任务清单
1. **实现登录页**：`gui_page_drawLogin` + `gui_page_handleLogin`：
   - 角色切换（管理员 / 学生）用两个按钮或单选；
   - 口令/学号输入框，回车提交；
   - 管理员：`auth_verifyAdminPassword` 校验；学生：`student_exists` 校验并写 `session`；
   - 成功 → `gui_app_setPage(PAGE_ADMIN_HOME / PAGE_STUDENT_HOME)`；失败 → toast 提示。
2. **实现管理员主页与学生主页骨架**：`gui_page_drawAdminHome` / `gui_page_drawStudentHome` + 对应 handle，先用 `widget_navBar` 画出导航，点击暂时只显示"功能开发中"。
3. **接上退出按钮**：点击退出时 `gui_app_cleanup` 后关闭窗口。
4. **删除测试页** `PAGE_TEST`。

### 验收标准
- [ ] 管理员输入正确口令 `admin123`（或 `admin_password.txt` 中的当前口令）能进入管理员主页；
- [ ] 口令错误不能进入，有错误提示；
- [ ] 学生输入已存在学号能进入学生主页，不存在的学号不能进入；
- [ ] 学生主页**看不到**任何管理类导航入口；
- [ ] 退出按钮能正常关闭程序。

### 注意事项
- **不要调用** `auth_selectRole` / `auth_loginAdmin` / `auth_identifyStudent`——它们内部有 `readString` 会阻塞；
- 改口令页面到阶段 5 再做，本阶段只需登录。

### 交付物
可用的登录流程；管理员/学生主页骨架

---

## 6. 阶段 5：管理员功能页（7 个页面）

### 目标
逐个实现管理员的全部功能页面，每页复用阶段 3 的控件和阶段 4 的导航框架。

### 任务清单（按此顺序，每页独立验收）

| 序号 | 页面 | 调用的 A 类业务函数 | 要点 |
|---|---|---|---|
| 1 | 学生管理 | `student_add/modifyName/deleteById/sortById` | 删除前确认弹窗，级联 `attendance_deleteByStudent` |
| 2 | 考勤登记 | `utils_validateSession`、`attendance_addRecord` | 逐行选状态，重写 `attendance_registerBatch` 流程 |
| 3 | 考勤查询 | `attendance_queryByStudent/ByDate/ByStatus` | 三种条件，结果填入表格 |
| 4 | 出勤统计 | `stats_calcStudent`、`stats_calcClassByDate/All` | 个人+班级，出勤率按现有口径 |
| 5 | 考勤预警 | `stats_getWarningList` | 超标行红色高亮，显示"旷课次数超标" |
| 6 | 数据备份 | `storage_saveAll/backupAll/restore*` | 保存、TXT 备份恢复，toast 反馈结果 |
| 7 | 修改口令 | `auth_verifyAdminPassword`、`storage_saveAdminPassword` | 三个输入框，重写 `auth_changeAdminPassword` 流程 |

### 验收标准（逐页）
- [ ] 学生管理：增删改查在 GUI 上的结果与控制台版一致，删除学生后其考勤记录一并消失；
- [ ] 考勤登记：日期/课次格式错误时有提示，登记后 CSV 中能看到新记录；
- [ ] 考勤查询：三种条件分别能查出正确结果；
- [ ] 出勤统计：数值与控制台版对同一数据的统计结果一致；
- [ ] 考勤预警：旷课 >3 次的学生被列出并显示提示语；
- [ ] 数据备份：备份文件生成，恢复后数据正确；
- [ ] 修改口令：旧口令失效、新口令可登录，重启后仍有效。

### 注意事项
- **每完成一个页面就编译运行一次**，不要写完全部再编译；
- 统计口径、课次格式、预警阈值一律用现有宏，不另起一套；
- 所有提示走 `gui_app_toast`，不用 `printf` / `ui_showError`。

### 交付物
7 个功能页面，每页有验收记录

---

## 7. 阶段 6：学生页面（2 个页面）

### 目标
实现学生角色的两个页面，并验证权限边界。

### 任务清单
1. **学生主页导航**：完善 `gui_page_handleStudentHome`，导航只连到"本人考勤"和"本人统计"。
2. **本人考勤页**：`gui_page_drawStudentSelf` + handle：
   - 调 `attendance_queryByStudent(session.studentId)` 显示本人记录；
   - 调 `stats_calcStudent` 显示本人出勤率与旷课次数；
   - 提供返回主页按钮。

### 验收标准
- [ ] 学生登录后只能看到"本人考勤""本人统计""返回登录"；
- [ ] 查询结果只含当前登录学号的数据，看不到其他学生；
- [ ] 无任何班级统计或管理入口（含隐藏入口）。

### 交付物
学生角色完整流程

---

## 8. 阶段 7：构建配置与整体联调

### 目标
把两套程序纳入统一的构建体系，做完整回归，清理临时文件。

### 任务清单
1. **更新 Makefile**：增加 `gui`、`gui-run`、`gui-clean` 目标，`.o` 文件分目录或加后缀避免两套构建互相覆盖。
2. **更新 `build.bat`**：增加 GUI 构建选项。
3. **更新 `.vscode/tasks.json`**：新增 `build-gui`、`run-gui` 任务；原 `build` 保持控制台版不变。
4. **更新 `.vscode/c_cpp_properties.json`**：C++ 配置 + easyX 头文件路径。
5. **整体回归**：按 `system_analysis.md` 的验收标准逐条走一遍 GUI 版。
6. **清理**：删除所有 `.o`、临时测试文件；更新 `gui_progress.md` 为全部完成。
7. **更新 `README.md`**：增加 GUI 版的构建、运行、登录说明和两套程序的关系。

### 验收标准
- [ ] `mingw32-make` 构建控制台版 0 错误；
- [ ] `mingw32-make gui` 构建 GUI 版 0 错误；
- [ ] 两个 exe 都能运行，共用同一份 CSV 数据；
- [ ] `system_analysis.md` 的验收项在 GUI 版上全部通过；
- [ ] 工程目录无临时文件残留。

### 交付物
最终可交付工程 + 更新的 README

---

## 9. 风险清单与应对

| 风险 | 出现阶段 | 征兆 | 应对 |
|---|---|---|---|
| `extern "C"` 写错导致链接失败 | 1 | `undefined reference to student_add` | 检查头文件宏位置；确认链接用 g++；确认 `.o` 是 gcc 编译的 |
| 中文乱码 | 1/2 | 窗口显示方块或乱字符 | 用 `gui_utf8ToGbk` 转换；确认 easyX 非 Unicode 版；必要时 `setlocale` |
| 误调 B 类函数导致阻塞 | 4/5 | 程序无响应、控制台等待输入 | 全局搜索 `readString`/`readIntInRange`/`ui_` 调用，改用控件输入 |
| 消息循环卡死或 CPU 占满 | 2 | 窗口无响应 / CPU 100% | 检查 `Sleep(16)`；确认 `peekmessage` 用法正确 |
| 控件命中区域算错 | 3 | 点 A 却触发 B | 统一用 `widget_hitRect`，坐标全部相对窗口左上角 |
| 表格数据未刷新 | 5 | 增删改后列表还是旧数据 | 每次操作后重新调用查询函数填充表格，不要缓存旧数组 |
| 两套 main 冲突 | 1 | `multiple definition of main` | 确认 GUI 编译时 gcc 带了 `-DGUI_BUILD` |
| 数据被两版同时写坏 | 全程 | CSV 格式错乱 | 不同时运行两套程序；每阶段结束先退出程序再操作文件 |

---

## 10. 给 CodeBuddy 的分阶段提示词模板

用户每阶段复制对应提示词给 CodeBuddy 即可。提示词已包含必要上下文，无需重复解释背景。

### 阶段 1 提示词

```text
请执行 GUI 移植的阶段 1「桥接验证」。先阅读 D:\IOT-pro\gui_design.md 和
D:\IOT-pro\gui_implementation_roadmap.md 的第 2 节。

任务：
1. 在 attendance_system.h 的全部函数声明外包 #ifdef __cplusplus / extern "C" 块；
2. 在 attendance_system.c 末尾把 main 函数包进 #ifndef GUI_BUILD ... #endif；
3. 创建临时 bridge_test.cpp（内容见路线图第 2.3 节），用 gcc 编译 C 文件、
   g++ 编译链接，运行确认窗口显示"状态：迟到"且中文不乱码；
4. 把结果写入 gui_progress.md。

约束：不要修改任何业务函数的函数体。如果编译/链接/显示任一步失败，
停止并报告具体错误，不要继续往下做。验证通过后删除 bridge_test 临时文件。
```

### 阶段 2 提示词

```text
请执行 GUI 移植的阶段 2「GUI 骨架与消息循环」。先阅读 gui_design.md 的
第 5 节数据结构和第 6.1 节 gui_app 函数定义。

任务：创建 gui_app.h/.cpp 和 gui_page.h/.cpp 骨架，实现空窗口、消息循环、
AppContext 生命周期、gui_textOut 中文输出、页面分发函数。
窗口 1000x640，中文标题，可正常关闭，Sleep(16) 控帧。

约束：
- 用普通 main() 入口，不用 wWinMain；
- AppContext 按 gui_design.md 第 5.3 节一次定义完整；
- 本阶段不实现任何业务功能，只保证窗口能跑。
完成后编译运行验证，并把状态写入 gui_progress.md。
```

### 阶段 3 提示词

```text
请执行 GUI 移植的阶段 3「自绘控件库」。按 gui_design.md 第 5.4 节结构定义和
第 6.2 节函数定义，创建 gui_widget.h/.cpp。

实现顺序：widget_hitRect → button → textBox → comboBox → table → panel/label/navBar。
然后建一个临时 PAGE_TEST 测试页，放按钮/输入框/下拉框/表格各一个，
逐项验证点击、输入、选择、行命中。

约束：
- 控件不做业务校验，只负责输入输出；
- 所有中文输出走 gui_textOut；
- 不追求美化，先保证功能正确。
验证通过后写入 gui_progress.md。
```

### 阶段 4 提示词

```text
请执行 GUI 移植的阶段 4「登录页端到端打通」。按 gui_design.md 第 6.3 节实现
登录页、管理员主页骨架、学生主页骨架，并删除 PAGE_TEST。

关键约束：
- 管理员登录调用 auth_verifyAdminPassword，学生登录调用 student_exists；
- 严禁调用 auth_selectRole / auth_loginAdmin / auth_identifyStudent，
  它们内部有 readString 会阻塞图形程序；
- 学生主页不得出现任何管理类导航入口；
- 提示信息走 gui_app_toast，不用 printf。

验收：正确/错误口令、存在/不存在学号四种情况都要实测。完成后写入 gui_progress.md。
```

### 阶段 5 提示词

```text
请执行 GUI 移植的阶段 5「管理员功能页」。按 gui_implementation_roadmap.md
第 6 节的顺序，逐个实现 7 个页面：学生管理 → 考勤登记 → 考勤查询 →
出勤统计 → 考勤预警 → 数据备份 → 修改口令。

每完成一个页面就编译运行一次，不要写完全部再编译。
关键约束：
- 只调用 gui_design.md 第 2.1 节 A 类可复用函数，严禁调用第 2.2 节 B 类函数；
- 统计口径、课次格式、预警阈值沿用现有宏，不另起一套；
- 删除学生时级联调用 attendance_deleteByStudent；
- 所有提示走 gui_app_toast。

每页验收后写入 gui_progress.md。
```

### 阶段 6 提示词

```text
请执行 GUI 移植的阶段 6「学生页面」。实现 gui_page_drawStudentSelf 和
gui_page_handleStudentSelf，完善学生主页导航。

要求：
- 调用 attendance_queryByStudent(session.studentId) 和 stats_calcStudent；
- 只显示当前登录学号的数据；
- 学生导航只有"本人考勤""本人统计""返回登录"，无班级统计或管理入口。
完成后验证权限边界并写入 gui_progress.md。
```

### 阶段 7 提示词

```text
请执行 GUI 移植的阶段 7「构建配置与整体联调」。
1. 更新 Makefile / build.bat / .vscode/tasks.json / c_cpp_properties.json，
   增加 GUI 构建运行目标，且不影响原控制台版构建；
2. 按 system_analysis.md 验收标准逐条回归 GUI 版；
3. 清理临时文件与 .o，更新 README.md 和 gui_progress.md。

验收：mingw32-make 和 mingw32-make gui 都能 0 错误构建，两个 exe 共用同一份 CSV 数据。
```

---

## 11. 进度跟踪表

在 `gui_progress.md` 中维护如下表格，每阶段完成后更新：

| 阶段 | 名称 | 状态 | 完成日期 | 验收人 | 备注 |
|---|---|---|---|---|---|
| 0 | 准备与基线 | 待办 | — | — | |
| 1 | 桥接验证 | 待办 | — | — | go/no-go 决策点 |
| 2 | GUI 骨架 | 待办 | — | — | |
| 3 | 自绘控件库 | 待办 | — | — | |
| 4 | 登录页打通 | 待办 | — | — | |
| 5 | 管理员功能页 | 待办 | — | — | 7 个子页面 |
| 6 | 学生页面 | 待办 | — | — | |
| 7 | 构建与联调 | 待办 | — | — | |

---

## 12. 小结

这条路线的设计思路是：**把最大不确定性（C/C++ 桥接 + 中文显示）压到阶段 1 一次性验证，把最大工作量（自绘控件）隔离在阶段 3 独立攻克，之后 11 个页面都变成机械的"拼积木"工作。**

给用户的一点提醒：阶段 1 和阶段 3 需要你在关键节点验收一下（窗口能显示中文、控件能点击输入），确认后再让 CodeBuddy 继续，可以避免后期大面积返工。其余阶段可以按提示词让 CodeBuddy 连续推进。
