# 当前架构与实施设计

Windows 桌面客户端以 Qt 6.10.3 为基线，见 [ADR-007](../ADR/007-qt-toolchain.md)。产品与验收状态见 [PROGRESS](../PROGRESS.md)。本文保留 M0/M1 的历史约束，当前实现以本节模块边界和各功能契约为准。

## 1. 运行边界与架构评审

- 桌面应用可离线运行。AppRuntime 组装窗口、托盘、单实例与可选账号能力。主窗口关闭后是否驻留取决于设置。QML 通过 TaskWorkspace 读取模型并提交命令，工作区将数据库操作排到专属线程。
- 账号与统计为可选路径。同步协调器经工作区向 DB worker 发送操作，Journal 与任务修改共用事务。服务端见[工程架构](server-architecture.md)。原生更新器独立构建，不接管业务事务。
- 构建边界为 daymark_core（领域、服务、存储）及 daymark_workspace（工作区实现）。主程序和两个集成测试共用工作区对象代码，分别生成元对象，主程序负责 QML 注册。layer_dependencies 检查源码直接引用，不能覆盖间接依赖或运行时信号。

### 工作区职责与调用方向

| 边界 | 职责 | 验收 |
| --- | --- | --- |
| AppRuntime → RuntimeProbes、WorkflowProbe | 启动与组装留在入口。验证模式才创建探针，定时器随引擎销毁。保留原 CLI | 启动、生命周期、窗口交互 |
| Main → TaskEditorSession，WidgetWindow → WidgetBrowseSession | 管理编辑草稿和冲突、分分类保存输入与定位。任务归属仍由工作区判定 | 编辑、切换分类、焦点恢复 |
| TaskWorkspace → TaskHistoryModel | 同一 ID 重选也递增请求序号。失败页不推进偏移，切库清空历史 | historyFencesSameSelectionAndFailedPages |
| TaskWorkspaceProjection → QueryService | 主窗、小窗、日历消费一致快照，区分导航与数据变化。就绪、忙碌、导航、日历日期、偏好各有变更信号 | unchangedMaintenanceDoesNotPublishBrowse |
| TaskWorker → TaskWorkspaceAccount 中的事务逻辑 | DB 线程独占连接。账号修改与出站队列同一事务，失败一起回滚。维护先查到期项，空闲仍检查工作区快照 | accountOutboxFailureRollsBackTask、accountMaintenanceBenchmark |
| Coordinator → AccountPort，Controller → TelemetryPort，DesktopTray → TrayPort | 控制器只消费所需命令及信号，具体实现由工作区和组件模型提供。资料代次隔离延迟返回。操作结束和本地提交分别通知 | layer_dependencies、同步、隐私、托盘恢复 |

### 同步与网络策略

1. 周期和提醒均未到期时，维护跳过写事务和两次同步图采集。预检出错即失败，正向命中仍由原业务服务裁决。首次加载仅推进到期周期。空闲预检时间不包含工作区快照读取。
2. 普通写入仅为命令推导生成差量图。导入、快照、身份映射和旧周期保留完整图。复用任务仓储事实，补读同步专用列，实体各规范化一次，再处理别名、后继边和身份映射。规范化失败终止提交。未引入跨事务缓存，真实写入成本仍随数据量增长。
3. Schannel 的常规 HTTPS 请求为连接和握手留出 45 秒无进展预算，请求发出后按 15 秒无进展中止，收发进度重新计时。退出、统计和非 Schannel 路径沿用原预算。保留证书与主机名验证，超时处理不自动重放写入。诊断按网络阶段记录预算。
4. Windows 在 Release 构建后运行 `test_performance.exe accountMaintenanceBenchmark`。从 server 目录设置 DAYMARK_QT_SYNC_TEST_EXE 指向本地 test_task_workspace.exe，执行 `go test ./internal/httpapi -run '^TestQtDesktopEndToEnd$' -v -count=1 -timeout=5m`。macOS 使用无扩展名的测试二进制，不能替代 Schannel 验收。

## 2026-12 工作区与日历边界

适用 P-02、P-05、P-10、UX-69。Qt/C++ 原有线程与信号继续使用。DB worker 串行读取任务、分类、周期，整组读取成功才替换工作区数据。日历由任务安排派生。维护比较保留完整业务字段和提醒队列，排除 UI 补算的分类顺序、父项删除标记与子项计数，禁止仅按任务版本忽略同步冲突。分类隐藏状态按父 ID 索引。切换资料后取消旧代次的暂停同步和历史请求。目标库读取失败时尝试恢复原库，同时返回失败。导出和预览只更新结果信息，导入成功才发布新快照。

服务层负责日历任务创建、修改、生成周期和删除，仓储提供同连接保存点与回滚。纯日期推进和日历校验进入 domain，导入与编辑复用。无 UI 交互、网络协议或 schema 变化，仅调整进程内职责。验收覆盖非空库静默维护、真实变化、日历事务失败、提醒、导入、分类和万条任务。依赖检查禁止 domain 依赖业务上层、persistence 反向引用服务。

### 第二轮实施约束

保持 P-01、P-02、P-05 和 UX-69。沿用 Qt 信号、值类型快照与 SQLite 保存点。维护只在数据库确认无到期周期和提醒时跳过写路径。读取错误必须报告，实际写入保留前后图、冲突及离线事务。Schannel 连接和响应分别计时，禁止跳过证书校验或重放写请求。历史分页以请求序号及资料代次失效。平台、账号、统计消费窄端口，QML 入口和窗口焦点不变。无协议或表结构变化，因只调整客户端内调度与对象边界。验收覆盖万条账号、双端同步、断连、托盘、资料切换、编辑与生命周期。

## 2. 模块与依赖方向

```text
main → app/AppRuntime（对象组装、生命周期）
             ├─ ui/QML ← models/ViewModel ← services
             ├─ services → domain + persistence/Repository
             └─ platform（窗口、通知、单实例、自启）
```

| 目录 | 职责与约束 | 首次落地 |
|---|---|---|
| src/app | 启动、服务对象所有权、退出协调；不承载查询业务 | 当前 |
| src/ui | QML 布局/交互/视觉；只消费模型和调用命令 | 当前 |
| src/domain | 领域值、IClock、验证、FieldPatch、Result；不依赖 QML/SQL | M1/M2 |
| src/services | 状态命令、查询语义、日历、重复、提醒、备份 | M2 起 |
| src/persistence | 数据库连接、迁移、Repository、SQL 和事务执行 | M1 起 |
| src/models | QAbstractListModel、请求状态与可翻译错误适配 | M2/M3 |
| src/platform/common | Qt 公共窗口能力与恢复计算 | M0 |
| src/platform/win、mac | 确有需要的原生薄适配，仅对应平台编译 | M0/M6 |
| tests | domain/persistence/services/integration 分层验证；临时数据 | 当前 integration |

按切片创建目录和类，不靠空目录或空接口假装架构完成。当前启动入口日后可替换具体服务，不引入服务定位器或通用 DI 框架。

## 3. 启动和退出

M1 初版历史记录：QApplication → 参数/数据目录 → QLockFile/QLocalServer → QML双窗口 → worker中开库/迁移/加载 → 服务就绪后启用任务命令。启动DB失败显示安全错误和重试入口，不覆盖原库；smoke用QTemporaryDir且等待DB/完整合成任务流程。关闭主窗口直接退出，退出屏障等待worker已接受写入完成；尚未启用托盘驻留。

M1 目标顺序：解析数据目录 → 单实例锁及本地唤醒 → 串行 DB worker → 打开 SQLite/检查版本 → 必要时一致性备份 → 迁移 → 创建服务/模型 → 加载 UI → 托盘 → 启动提醒和跨天刷新。第二进程只发送激活请求，不打开写连接。唤醒服务尚未就绪时有限重试，不能忽略启动竞态。

启动迁移失败：不加载可写业务 UI；展示错误码及恢复步骤，不尝试自动删除/重建用户库。当前预览没有业务 DB，所以尚无这一分支实现。

目标退出顺序：停止接收新命令 → 处理/保留详情未提交文本 → 等待已接收写队列完成 → 保存 UI 设置 → 关闭 DB worker 内连接 → 释放锁。退出失败显示具体阻塞原因，不静默丢弃编辑。

## 4. 线程与命令提交

UI、QML、QAbstractListModel 只在 GUI 线程；DB worker 拥有唯一写连接，连接必须在所属线程创建、使用、销毁。初期所有 Repository 查询也在该 worker 执行，避免连接跨线程；后续读连接优化需实测支持。

用户命令携带 requestId、taskId、期望 rowVersion 和字段 patch。GUI 适配层进入 pending，worker 验证并在事务中执行，成功返回已提交结果和 ChangeSet。GUI 线程接收结果后更新模型并发完成信号。失败保留原模型与输入草稿，允许重试；禁止只在界面“先完成”而忽略落库失败。

跨领域操作（删除项目并迁出任务、完成重复实例并生成下一项）由一个应用命令定义事务边界，Repository 不在内部擅自提交半个操作。普通写失败不丢旧值；命令重入通过 pending 限制和 rowVersion 冲突识别。

## 5. 数据与迁移

业务表采用 TDD §3.2 的 areas/projects/headings/recurrence_templates/tasks/checklist_items/tags/task_tags/task_view_order；M1 交付首个 migration 后即视为历史，不再覆盖。schema_version 由 MigrationManager 管理 PRAGMA user_version。

应用库启用 FK、WAL、busy_timeout。迁移计划：读取现有版本并拒绝新于程序的 schema → 对非空既有用户库创建一致快照 → 在事务中按顺序执行迁移 → 验证 FK/版本 → commit。备份失败停止迁移；失败回滚，不修改历史脚本。VACUUM INTO 在事务外的实际可用性由测试确认。

数据路径来自 QStandardPaths；测试通过构造参数注入 QTemporaryDir；当前 smoke 不打开任何业务库。设置存在 QSettings，业务数据不得写入源码、程序目录或 QSettings。

## 6. 视图与刷新

QueryService 以 QueryContext.localToday 和项目有效状态统一解释 PRD §1.3；主列表、日历、组件共享服务和任务 ID。今天与 Anytime 可重叠；日历项只是引用，不是任务副本。

ChangeSet 包含实体 ID、字段、原/新日期及归属。先刷新受影响视图快照，再按 ID 使用插入/删除/移动/更新信号发布；默认不高频全表轮询。10k 基准之前不承诺性能。午夜由下一本地午夜计时触发；唤醒/系统时间或时区变化时由平台事件与可控的兜底检查刷新，IClock 可替换。

## 7. 悬浮窗恢复

### W-01 当前接口

AppRuntime持有QtWindowPlatform、WidgetViewModel、QQmlApplicationEngine，按此顺序声明以保证窗口先于模型销毁。QML模块注册不可由QML创建的WidgetViewModel类型，启动时通过required property注入；QML加载后由C++找到独立组件窗并绑定模型，再显示。

IWindowPlatform的prepare/setAlwaysOnTop/resize/setVisible/startMove返回WindowResult（None、WindowUnavailable、OperationRejected、MoveUnsupported）。这是窗口端口错误值，领域操作使用 Result。模型将错误转为可翻译提示，并且只在尺寸切换成功后提交mini状态。visible/alwaysOnTop读取QWindow并监听信号，处理外部关闭与销毁。

QtWindowPlatform.prepare解除QML嵌套Window的transient parent，避免取消置顶后仍因owner关系压住主窗；设置Tool和Frameless。置顶变化保存/恢复几何及原可见性，隐藏窗口不会被误显示。窗口操作不调用requestActivate；是否真正不抢焦点需平台实测。拖动使用 [Qt 6.10 QWindow.startSystemMove](https://doc.qt.io/qt-6.10/qwindow.html#startSystemMove)；offscreen/minimal明确返回不支持，禁止作为原生拖动PASS。

Qt成功接受flag不等于OS窗口层级已验证；两者在验证记录中分开。以下恢复/穿透/持久化仍为后续设计。

WidgetViewModel 管理 show/hide、mode、alwaysOnTop、clickThrough、locked；IWindowPlatform 负责实际窗口操作与能力报告。正常模式/迷你模式与穿透开关分别存状态，避免关闭穿透时丢掉原布局。

仅在托盘恢复动作已注册且主窗口设置入口存在时允许启用穿透；托盘不可用时禁用穿透并给原因。修改 flags 可能重建窗口句柄，适配层恢复可见性、几何和焦点策略；失败返回错误，UI 不显示已生效。

位置记录 screenName、DIP 矩形、DPR、归一化位置与像素诊断值；恢复优先使用 DIP 和当前 availableGeometry，确保至少 48 DIP 表头可达；屏幕丢失回主屏，提供重置。背景 alpha 只作用于背景 Rectangle，文字独立保持可读。

## 8. 当前待决问题

- macOS Qt.Tool/Spaces/全屏与不抢焦点的实际行为，需 M0 原生测试后决定是否增补 AppKit。
- 正式发行使用的 Qt 许可来源、NOTICE、签名和打包条件，M7 前核实；当前安装的许可客户端有诊断输出。
- 标题计数已按ADR-009落实为Unicode标量值并验证补充平面字符；若后续要求按字素簇计数需新ADR。
- JSON 字段名基线有 format_version/export_version 两种表述，M2-07 以带版本的格式契约和 round-trip 样本明确，M7 导入前冻结。


### P-02 / P-05 账号写入差量设计与自审

1. 目标为万条账号库编辑一条任务时避免序列化无关任务，未登录仍用原事务。
2. 复用 C++ 值对象及 Qt 容器，不引入长期缓存、第三方库或逐行触发器。
3. TaskWorker 在保存点内采集前帧、执行一次命令、采集后帧。Mapping 仅为 Journal 组装差量。Journal 继续使用原命令与依赖生成器。
4. 帧随命令销毁，切换资料不共享。保留所有排序范围、分类、标签、规则及前后任一帧引用的父项。
5. 协议不变，因上报仍使用原 DTO。含身份映射及旧周期时完整编码，导入及远端合并不使用差量。
6. JournalFrame 保存普通任务的值及其索引。只有两侧同 ID 且完整值相等的普通任务才可省略。新建、消失和改变均保留。复杂元数据、周期和关联任务保留原编码。
7. 数据库不变，未新增表或列。读取或记录错误使整个保存点回滚。
8. UX-69/77 保持编辑与小窗展示语义，遵循 HIG 状态一致性。用户无需配置或确认。
9. 时间开销仍含线性读取，内存只保留本事务所需的快照。不得仅根据版本号判断相等。
10. 验证同标题修改、父子新增、排序和混合字段，比较完整与差量命令、脏键及快照。覆盖入队失败与双端冲突。
11. 自审发现新子任务依赖旧父任务，故必须取两帧的父项并集。禁止将稀疏结果当作服务器全量快照。
12. 回退可将普通写入改回 Mapping::capture，持久数据无迁移。
