# Daymark 当前进度

## 4.3.3 Windows 已发布（2027-01-01）

[正式候选](https://github.com/downdone/daymark/actions/runs/53082419952)对应提交 3bc7945。Windows x64 CTest 56/56、QML 生命周期 4/4、打包均通过。账号同步、主分支及源码流水线成功。[正式发布](https://github.com/downdone/daymark/actions/runs/53084727737)完成项目自签名、独立部署、匿名安装与 4.3.0 → 4.3.3 公开升级验收。已核对[最新发行页](https://github.com/downdone/daymark/releases/tag/v4.3.3)的安装包、便携包、校验文件和签名更新清单。真实用户网络、物理多屏、读屏与非 Windows 平台未补验。

## 4.3.3 Windows 修正

4.3.2 候选 53079686203 编译通过，55/56，年历测试在 2027 年进入当前年后查找 2026 年日期。UX39 固定测试年份，保留跨月日期唯一选中、焦点及独立年历回到今天的检查。

## 4.3.2 Windows 修正

4.3.1 标签已公开，Windows 候选 53078545717 因测试变量 small 与 MSVC 平台宏冲突未生成发行包。改为 deltaCommands，保留命令、脏键和兼容性断言。4.3.0 仍为上一托管版本。

## 4.3.1 Windows 候选（2027-01-01）

UX-69/77 小屏补验通过。设置关闭后虚拟指针重新进入 Mini，改为仅离屏测试移动虚拟指针到组件外，保持悬停保护与原 1.4 秒断言。独立菜单重排时限制底边，标准书签测试预留左侧空间。800×800 离屏 150% 全流程至 293 通过，无 QML 警告。Release 构建、all_qmllint、15 项版本测试与发布预检通过。公开升级起点 4.3.0。

## 2026-12-31 架构收尾

- 普通账号写入在同一保存点内比较前后任务值，只省略未变且无关联的普通任务编码。保留两帧涉及的父项、排序和复杂记录，身份映射、旧周期等回退完整路径。修复排序数组身份重映射时的重复复制。未改数据库、同步协议或服务端。
- Windows Qt 6.10.3 Release 性能测试 9/9。万条合成数据同库回滚对照，单条任务编辑的采集与记账从完整路径 1390 ms 降至差量 222 ms。空闲维护预检 2158 µs。前者仍含线性读取，后者不含工作区加载，均为单次本地值，不代表公网耗时。对照出站命令、脏键、版本和新增子任务的父项、排序。
- Schannel 普通 HTTPS 请求允许 45 秒连接等待，发送后 15 秒无进展超时，保留证书验证，不自动重放写操作。Go TestQtDesktopEndToEnd 本地真实服务联测通过（76.82 秒），覆盖双端增量、离线恢复、冲突、导入和退出。未验证用户网络。
- 分组 CTest 首轮 39/40。关闭账号窗口后等待主窗重新激活再发键盘事件，标题栏两项复测通过。最终标题栏、小窗、分类与桌面渲染专项 7/7。未执行完整发行矩阵，未部署或发布。

## 2026-12-31 小窗展开空白任务

UX-69/77、P-13。按 HIG 内容优先、状态一致性，验证主窗隐藏时 Mini 条与展开列表的同一任务、标题可读性、完成和标记状态。保持键盘焦点、缩放和滚动位置。风险为异步创建未完成、切换时读到旧行。无协议与表结构变动，仅修复显示。

- 展开后在可见任务行核对标题、文本尺寸及完成、父项、关注、置顶图标。异常时只重新创建该行展示内容，保留行对象及列表位置。排除删除、完成中和拖动中的行。无定时轮询。
- 常规离屏切换未复现用户现场故障。category_navigation 新增临时分类、主窗隐藏、Mini 期间新增任务、主动清空隐藏标题、回车展开验证恢复。Windows Qt 6.10.3 Release 构建、all_qmllint、category_navigation、widget_pointer_ui、widget_workflow、widget_window、desktop_surfaces、desktop_rendering 通过。150% 离屏分类场景带 PNG 采集通过。真实用户设备的触发原因、物理桌面、macOS 与 Linux 未验证。

- 补充 1920×1080、150% 软件离屏 desktop_surfaces 全场景通过，QML 无警告。小窗在缩放软件后端直接绘制图标，主窗保留滚动裁剪。菜单位置验收考虑屏幕底边，收起反转验证实际中间帧的尺寸、透明度与旧动画回调。额外 800×800 离屏 150%（约 533×533 逻辑尺寸）菜单定位通过，stage 118 空闲 Mini 转球未在 1.4 秒内完成，该极小屏全流程未通过。

## 架构实施第二轮 2026-12-24

实施范围及接口见[架构边界](design/architecture.md)。本轮覆盖同步、托盘、统计端口、数据库工作线程、快照投影、历史分页、主窗与小窗会话及运行探针。未修改表结构或对外协议。

- Windows Qt 6.10.3 MinGW Release 全目标构建及 all_qmllint 通过。补导出 core 元对象信息，消除抽象基类引起的 QML 类型告警。分组 CTest 共 41 个不同目标通过。离屏 UI 18/18，统一提醒资格筛选后回归 24/24（含重复的账号 UI）。独立工作区 Qt Test 61 通过，UX34 工作区 13 通过。验证了出站表拒写时任务回滚、解除拒写后只入队一次、同 ID 迟到历史响应失效、五次无变化维护无新增提交通知。
- 1 万条合成账号任务，完整前后图采集由 5857 + 5917 ms 降至 2032 + 2080 ms。预检与领取共用筛选条件，避免已完成或归档任务误触发。最终空闲到期预检实测 1446 µs，出站队列为空。均为单机单次分段数据，不等于交互耗时。真实变更仍走完整事务，未覆盖极大库或大量到期提醒的延迟分布。
- 工作区跳过的真实服务用例已由 Go TestQtDesktopEndToEnd 单独通过。默认 Schannel 在最终构建用时 77.28 秒，覆盖原生凭据、双端增量、离线恢复、冲突、千条导入、退出断网和账号隔离。首轮 15 秒握手超时在此环境已解除，未确认外部网络的证书链延迟来源。未访问用户库、部署公网或发布。未验证物理桌面、macOS、Linux 和完整发行矩阵。

## 2026-12-24 架构审查

按 P-02、P-05、P-10、UX-69 审查数据流。见[架构边界、剩余风险及验收](design/architecture.md)。本地改动，未发布。

- 修复前，非空临时库连续维护 5 次触发 5 次 widgetBrowseChanged。修复后同一用例为 0 次，任务模型未重置。任务日历共用快照，加载、维护、应用导入省去为日历再次读取全部任务。导出与预览不再重建工作区。分类隐藏判断由逐项扫描父节点改为索引查找。
- 切库、同步及导入统一读取快照，拒绝部分结果。切库清理历史加载状态、循环记录与通知，暂停同步按资料代次取消。日历命令移至服务层，仓储保留事务边界。构建图中 4 个工作区实现单元由三组重复编译变为共享一组，保留各消费目标的 moc。
- Windows / Qt 6.10.3 / MinGW Release 全目标构建通过。分组 CTest 29 个不同目标通过（核心、契约、存储与性能等 13，工作区与集成等 7，离屏 UI 9）。沙箱内两项回环断连/超时断言及离屏启动失败，使用同一二进制在沙箱外通过。工作区中单独要求 Go 服务的用例由下述独立测试覆盖。
- Qt 与临时 Go 服务 TestQtDesktopEndToEnd：默认 Schannel 在 capabilities 的 connecting 阶段约 15 秒超时 S000-C103，原因未确认。仅在测试进程选择 OpenSSL 后通过（52.38 秒），保留证书验证。未修改生产 TLS 或超时。未执行完整发行矩阵、物理桌面验收、macOS/Linux 验证或公网部署。

## 4.3.0 Windows 已发布（2026-12-12）

复看原生浅色、深色焦点及 224 DIP／200% 窄窗截图。标准书签维持 24 DIP 可见高度、32 DIP 操作区及 4 DIP 行距。文字放大时行框适当增高，窄窗优先保留任务阅读空间。中性色承托、分类短色标及无框纸面与 Daymark 的任务优先层级一致。视觉自审通过。

[4.3.0 发行页](https://github.com/downdone/daymark/releases/tag/v4.3.0)已公开 Windows x64 签名安装包、便携 ZIP、校验值及签名更新清单。标签对应提交 `15511d5bc256e3bf67ea146633b4ab6da889831d`。[正式 Windows 候选](https://github.com/downdone/daymark/actions/runs/48928556422)的 CTest **55/55 PASS（533 秒）**，无失败或跳过，QML lint 与打包门禁通过。[签名发布流程](https://github.com/downdone/daymark/actions/runs/48930508557)的签名、独立部署、发布、匿名安装与从 4.2.1 的公开在线升级均通过。

GitHub 公开资产 SHA-256：安装包 `fc5fc6e8ad0e3413098ad20f52a9acb07855702f2dec5185e93d40a0d0966ef3`，便携包 `b1babdef599e4ae2f68c2f6d82b259440a82a9c47d5e5e868be2a801350d46ed`。沿用 schema 12 和现有同步协议。物理混合 DPI、多屏、读屏、触控、长时间暗色合成与 macOS 的实机验证边界仍适用。

## WGT-12 书签比例、间距与品牌复核（2026-12-12）

按[产品哲学](product-philosophy.md)、[全局视觉系统](design/global-visual-system.md)及 P-13／UX-09、11、75、77 复核。明确 36 DIP 内轨、48 DIP 常态书签与测宽展开；视觉色面 24 DIP、操作区 32 DIP、行距 4 DIP。用实际任务、窄窗、浅深色与键盘状态验证桌面密度、正文与分类的层级。

纸面向中性色收敛，色标沿用主窗分类色，侧轨向正文渐隐。原生截图发现 224 DIP／200% 下任务标题可读空间过少。左侧有预留空间时将内轨收至 44 DIP，极窄大字任务允许两行，快添使用短占位词。贴左屏边保留所需的内轨空间。

Windows Release 增量构建、QML lint、桌面表面／桌面渲染／分类导航及小窗工作流通过。原生截图确认 48 DIP 常态宽度、按字宽展开、透明切角、独立键盘焦点以及 224 DIP／200% 下 44 DIP 内轨与两行标题。初始拖排夹具存在分类顺序随机性导致目标滚出视口，修正为先布置可见的同级顺序再拖排，复测通过。证据在外层工作区临时 `tmp/daymark-bookmark-rhythm.png.desktop-*.png`、`tmp/wgt12-rhythm-native-errors.log`、`tmp/wgt12-rhythm-reviewed-tests.log` 和 `tmp/wgt12-rhythm-workflow.log`。

## WGT-12 书签纸面与状态精修（2026-12-12）

按 P-13 与 UX-09／11／75／77 减轻常态边缘，设计静态纸面渐变和完整状态。重点验证两主题、焦点与当前叠加、排序占位、任务接收反馈、透明切角与原生命中。

已落实 3.5 个百分点的渐变差，普通、悬停和当前项使用无描边纸面，键盘焦点拥有独立描边。按下、排序占位、接收／拒绝任务及不可用各有单独反馈。键盘导航记忆分类键，避免设置列表当前索引时抢走键盘焦点。排序探针先滚动到可见落点，再用指针操作。

Windows Release 增量构建、QML lint、三个受影响的 CTest 通过（33.93 秒）。原生书签专项确认浅色当前项没有描边、深色 200% 指针展开不切换当前项、键盘焦点独立且透明切角仍可命中下层。浅色和深色截图已目视，渐变两端为实体颜色。证据见外层工作区临时 `tmp/daymark-bookmark-paper.png.desktop-*.png`、`tmp/wgt12-paper-native-errors.log` 和 `tmp/wgt12-paper-tests.log`。

## WGT-12 书签本体精修（2026-12-12）

在已验证的轻盈书签布局上精修轮廓、分类配色和交互状态。按 P-13 与 UX-09／11／75／77，保留正文面积，单独标记当前、悬停和焦点；验证新切角的透明命中及浅深主题。

左上软角、左下小斜切，右端平接。复用 Daymark 浅深分类色，经底色和短色标呈现；选中加重字重与短色标，拖影复用轮廓。外伸输入区域跟随切角。拖排的自动滚动热区放到书签列表两端之外，停在首尾书签仍能稳定预览落点。

Windows Release 增量构建、QML lint、小窗工作流、分类导航与桌面渲染 3/3 通过。原生浅色与深色 200% 截图已目视，探针确认外伸纸面纳入原生区域、透明切角排除在外。证据见外层工作区临时 `tmp/daymark-bookmark-style.png.desktop-*.png`、`tmp/wgt12-style-native-errors.log` 和 `tmp/wgt12-style-tests.log`。

## WGT-12 轻盈书签实施（2026-12-12）

按 [WGT-12](design/widget-light-bookmarks-implementation.md) 接入小窗原生布局。100% 文本下内轨 36 DIP、常态外伸 16 DIP、色面 24 DIP；标题和快添横跨面板，悬停或聚焦时同一个分类控件向左延展。分类目录增量更新，支持全量分类滚动、直接同级拖排、任务投放、受控选色与当前资料的本机简称。保留固定全名模式和日期／完成范围设置。写入沿用原事务及版本检查，后台维护期间允许拖动并有界排队，释放后才提交。旧面板尺寸按旧侧栏语义迁移，透明预留区不写入持久尺寸。

Windows Release 构建、QML lint 通过。相关 CTest 8/8 通过（142.00 秒），覆盖启动、桌面表面、渲染、分类导航、小窗工作流、窗口、工作区与目录服务。静默启动设置与已有 10k 数据性能回归另 2/2 通过。原生 Windows 双进程测试在当前系统缩放和强制 Qt 缩放 1.25／1.5／2 下通过：书签能命中，透明缝隙命中后方进程，切到 Mini 清除书签区域。原生 Qt 浅色、深色 200% 书签截图专项通过并目视。证据位于外层工作区临时 `tmp/wgt12-verified-tests.log`、`tmp/wgt12-extra.log`、`tmp/wgt12-native*.log` 和 `tmp/wgt12-bookmarks.png.desktop-*.png`。

物理混合 DPI、多屏切换、长时间暗色桌面合成、粗指针尺寸与读屏未验收，macOS 本轮跳过。已有性能用例是核心任务投影和查询基准，未单独获取 100 分类新 UI 的前后帧成本。当前为本地实现与验证，版本发布另行授权。

## 分类导航审查与笔记研究落盘（设计，2026-12-12）

轻盈书签视觉定稿及实施契约已落盘：[WGT-12](design/widget-light-bookmarks-implementation.md)。替代WGT-11§17的54px轨道候选：内占宽36、普通签宽52／外伸16、色面24／行命中30、未选中约5%轻色面；同宽面板任务增加18px空间。软件架构明确稳定分类投影、单Entry／根级拖动会话、共享提交刷新、面板与透明画布分离、复合原生命中；列出接口、无schema／网络变化、尺寸迁移、HIG映射、失败边界和S1～S5门禁。自审允许进入原生POC，未实施产品代码。

精修原型浏览器鼠标自动化8/8检查及8／20分类×浅深4组几何检查通过；同一360px面板，hover书签52→92向左延展，右端／任务位置不变；20类原处滚动，无横向溢出。浅色静态／hover截图已目视。证据在外层工作区临时tmp/light-bookmarks-bookmarks-check.json及tmp/light-bookmarks-*.png；仅合成浏览器输入与DOM命中，深色视觉、Qt、Windows原生复合输入／物理合成和DPI均未验证。当前轮不改运行代码，Qt构建与CTest未重跑，不宣称缺陷已修复或已发布。

抽出书签定稿前微调：用户确认效果正确，分类高34→30 CSS px，常态外伸8→16px，短全名hover宽度下限92→108px；右端与面板／正文不变，触屏另保留44px命中。浏览器鼠标自动化8项及8／20类×浅深4组几何检查通过，hover截图已目视，详见WGT-11§17。仍属原型微调，未实施应用代码或宣称Qt／原生透明命中通过。

用户选择嵌边页签并要求架构后实施，已开始源码／工具链审查，尚未修改应用；随后用户提出透明左预留区、固定蓝线边界、书签向左抽出，明确“先设计原型”。按最新指示暂停产品实施，补WGT-11§17及交互原型。浏览器实际Input鼠标注入的hover／指针抓取改序与透明DOM命中8项检查通过，8／20类×浅深4组几何检查通过，3张截图已目视；这不是Windows透明窗口输入区域或Qt通过。原生区域／贴屏／DPI／形态事务须在架构中闭合后再实施。

方案一固定结构后的样式发散：无框索引／嵌边页签／柔角胶囊／骑缝色脊，保留全分类、54px标准轨道、全名补全及直接分类／任务拖放。96组浏览器有限几何检查及20项模拟交互断言通过，4张浅色截图已目视；深色未做视觉与对比度验收、Qt／物理输入未验证。详情见导航创意研究§9，未修改产品代码或发布。

用户授权简单验证：完成三种模型的浏览器实际几何36场景检查，以及15项模拟指针／拖放事件断言，详见导航创意研究§8。320px／8类／100%时：横排短名宽54px能完整显示8项，竖签宽38px只完整6项需滚动，顶部带占高82px。初步保留横排短名作为深化基础；未做Qt、物理拖动、深色／DPI或同步验收，未改产品运行代码。三个截图已目视检查；离线图标资源缺失不计为完整视觉通过，临时浏览器已关闭。

按用户要求开展官方机制调研及发散，新增[导航创意研究](design/widget-navigation-idea-research.md)：Photoshop、JetBrains、OneNote、VS Code及Apple HIG来源，提炼8个方向并按全分类／紧凑／直接操作初筛。区分空间模型、全名补全和视觉外形，未定稿、未画新原型、未改运行代码；概念判断不是实测结果。

暂停继续画原型，先汇总[小窗需求基线](design/widget-requirements-baseline.md)WR-01～WR-17：全分类常驻、默认紧凑占宽小、全名可读、直接排序、任务投放及既有编辑／完成／刷新／窗口边界必须同时成立。完整宽目录不是硬要求，书签／回形针只是视觉探索。原§16候选标准宽度未获确认，不可作为已冻结方案。当前仅需求汇总，未新增设计、运行代码或测试通过声明。

需求纠偏：§15无常驻目录候选因不满足“全部分类可见、直接快速改序”评审未通过，不进入实现。新增WGT-11§16 R1～R10硬性需求与验收门禁，布局回到常驻完整目录＋任务工作面；紧凑只缩名称、不筛掉分类。修订原型8个合成分类全部可见，直接分类拖排、任务投放与完整页面能力仅用于交互探索，Qt与真实同步仍未实施验证。

用户进一步要求从整个页面而非分类造型重设计：WGT-11§15新增“范围→执行→捕捉”完整小窗候选，含标题与窗口职责、内置轻导航、完整分类目录、原行编辑、常驻快添、完成区及窄窗取舍。快捷分类来源、编辑草稿和复杂子任务仍需闭合，原型不能代替现有完整安排能力；未修改应用运行代码或发布。

方案C“外沿书签”已按新竞品截图补入WGT-11§14及三案原型：分类贴内容外沿、当前项与悬停项向外延展、正文不重排。明确外侧仍占实际窗口空间，透明余量命中、贴屏翻向及DPI须原生验证；不新增多个透明窗口。三方案片段／JavaScript语法静态检查通过，浏览器呈现、Qt和物理窗口命中未验证；未改产品代码或发布。

补充用户要求的两案对照：A为可配色索引签，B为从零推导的无常驻侧栏标题切换器，详见WGT-11§13。已有分类color_key与受控色组可用于低风险落地；任意HEX不是现有服务已支持的能力。合成原型支持改色、分类切换、排序及右键替代，结构／JavaScript语法静态检查通过；未做浏览器运行或Qt实机验收，未修改运行代码。

用户确认不能拖动的是左侧分类改序。[WGT-11](design/widget-category-navigation-redesign.md)已记录源码证据：延展名称Entry的手势被`!entry.extension`禁用；简单放开仍会因起拖展开整列、收起来源浮层产生抓取风险。另记录后台busy／通用browse通知取消手势的潜在问题，未将源码推断冒充现场复现。

设计采用可读短名索引签、同一控件延展、根级拖动会话和稳定几何；明确分类排序插入线与任务移动整行目标、窗口锁定与内容拖排、相关变更与无关刷新之间的边界。含替代方案、HIG映射、架构／接口／无schema和网络变更说明及原生验收矩阵，仍待实现，不宣称缺陷已修复。笔记与任务产品边界另有本机研究记录。

本轮仅文档与交互设计对照，不修改应用运行代码、用户数据库、发布版本或Git远端；不重复构建已发布二进制。交互原型不能代替Qt指针抓取、物理透明合成或混合DPI验收。

静态检查通过：设计文档相对链接、原型片段结构／唯一ID／两种方案、Node JavaScript语法、git diff --check。原型未做浏览器运行验收；Qt构建与CTest本轮未执行，缺陷仍待实现修复。

## 4.2.1 Windows已发布（2026-12-11）

[发行页](https://github.com/downdone/daymark/releases/tag/v4.2.1)已公开Windows x64安装包、便携ZIP、散列与签名更新清单。注释标签及运行源码固定为`8a262d70445b0f657fae48ecb36b7004572c05d3`。本轮五项需求均已实现：开机静默选项、分类同级拖排、任务跨分类拖放／脱离确认及撤销、紧凑索引签单行延展、分类已完成分组／分页／恢复。无变化维护与同日分钟检查不再反复刷新列表；完成行退场与保留后恢复的状态分开处理。

[Windows正式候选](https://github.com/downdone/daymark/actions/runs/48738611527)完整CTest **55/55 PASS（546.91秒）**，额外生命周期4/4、QML lint、目录／打包门禁通过。[账号与同步](https://github.com/downdone/daymark/actions/runs/48738610708)通过。[签名与公开验收](https://github.com/downdone/daymark/actions/runs/48741379932)的sign、validate、publish、verify-installer、verify-update全部PASS。独立Windows确认清理SDK环境、真实窗口及本地Qt/CRT；匿名安装实测运行中取消／确认强关修复、Unicode／空格路径、迁移备份、清理及卸载保留资料。匿名生产Qt **4.1.3→4.2.1**自动准备、保存退出重启、持久提交／RUNNING、旧EXE清理、未知／修改文件与合成SQLite保留均通过，schema12不变，无fixture配置覆盖。

便携ZIP SHA-256：`a27463e593e1a8f61413a00aa57576261e8050e20b1eb18918d62e2db364931c`；安装包SHA-256：`8c1977219a7b2db00b487fee3e55db0ee86d5d1f63f6c0bf56766ef02c43cba4`，均与公开资产digest一致。4.2.0只保留源码和失败候选，不覆盖标签或补发其二进制。

本地原生分类全链、Win32菜单专项、静默首帧／唤醒、签名原生开机入口和退出孵化收尾已验证，原stage280菜单及销毁创建警告边界已闭合。测试后端与产品原生菜单的区别见下方收尾记录。长期物理透明合成频闪、真实注销登录、混合DPI／多屏／读屏及macOS仍未实机验收；不把回归与合成测试当作这些场景通过。项目自签名不具有Windows公共发布者信任。

## 4.2.1完成反馈修复记录（2026-12-11）

4.2.0正式候选48734637994完整CTest为54/55，desktop_surfaces在UX38阶段13完成退场反馈失败，其余54项（含新的widget_workflow和分类导航）通过。定位：新增完成项保留逻辑在operationFinished成功时过早清除completing；ListView延后派发onRemove时便不再启动原退场动画。改为仅失败或任务仍留在小窗投影时清除；移出列表的行保留标记直到退场，新增详细诊断不放宽断言。4.2.0公开标签保持不变，修复递增4.2.1。修复后本地Release构建、QML lint和desktop_surfaces／widget_workflow／desktop_rendering三项相关回归3/3 PASS（84.19秒）；版本元数据单独递增，4.2.1精确版本的完整构建测试结果见本页发行记录。

补充4.2.0开机签名入口的隔离端到端证据：临时签名seed与索引、capabilities解析入口、原生updater --autostart实际启动托管测试程序通过，未修改真实Run项。此结果验证原生入口，不冒充真实OS登录或生产更新通过。


## 4.2.0实施与候选记录（未发布二进制，2026-12-11）

用户授权完整收尾后发布。4.2.0新增静默开机、分类拖排、任务跨分类移动／撤销、单签延展及当前分类完成项，schema12／网络协议不变。已按设计§14补签名updater的--autostart入口与CLI能力回报，在线升级保留旧根入口时不依赖新bootstrap参数；升级提交后刷新同一安装已启用的Run项。资料/签名/恢复检查保持。

收尾结果：Qt6.10.3 Windows Release构建和QML lint完成，启动／单实例／查询／分类／原生更新测试6/6 PASS（28.12秒）。原生widget-workflow退出0，等待异步孵化完成后退出，无此前创建中对象销毁警告。分类菜单原生专项曾停在stage279：只读栈证实Qt已缓存原生TrackPopupMenu，而测试期待窗口后端；现仅对categories/index-tabs隔离探针在QML创建前指定Qt菜单后端。完整分类原生场景通过至stage294并退出0、warnings=false，已检查暗色200%截图；独立task-menu实测真实Win32菜单、各层级和键盘入口退出0、warnings=false。未调整产品菜单后端或放宽断言。最后小窗／工作区／分类回归3/3 PASS（44.37秒）；正式候选待补录。

发行说明、版本与源码隐私预检通过；GitHub直连及现有授权已核实有效。准备提交并原子推送main和v4.2.0注释标签，由Windows正式候选执行完整CTest、签名、匿名安装和4.1.3升级验收。物理长时透明合成、真实注销登录、混合DPI／读屏／macOS仍未实机验证。


## START-02／WGT-10完整切片已实现（2026-12-08）

已落实[完整设计](design/widget-compact-navigation-and-startup.md)：开机静默偏好／启动来源与后台单实例；同级分类原子拖排；子任务脱离确认、子树跨分类移动与一次撤销；分类完成项统一查询、日期范围、分组收展／分页及恢复；索引签单行延展与固定目录。设置和使用说明同步更新，沿用原SQLite schema及网络同步事实，无新依赖。

频闪处理有明确代码证据：后台维护不再短暂禁用“添加任务”；无变化维护不发布小窗列表／目录快照；同日分钟检查不再无条件刷新，跨日仍立即重算。后台确认的快添最多排队一次，在实际执行前重新校验文本／资料身份／分类；维护期间输入和IME焦点保持。测试覆盖5次维护和3次分钟检查零列表通知；不等同于物理DWM频闪已完全消失。

验证：Qt6.10.3 Windows Release构建、QML lint完成；完整CTest **55/55 PASS（538.00秒）**。随后截图自审修复“今天”意外出现已完成0分组，增加排队保存、后续修改拒绝撤销和根启动器--autostart用例；末轮task_workspace、widget_window、update_windows_flow **3/3 PASS（60.63秒）**，最终widget_workflow、desktop_surfaces、desktop_rendering、category_navigation **4/4 PASS（92.11秒）**。中途重复onOpened导致QML加载失败，已删除重复处理器，失败日志保留，不以首次全绿掩盖末轮失败。

原生Windows：静默专项 **退出0**，实际托盘可用时主窗隐藏，手动唤醒通过；最终widget_workflow **退出0**，实际指针分类拖排、完成组收展／恢复、后台排队恰好一次通过。已目视检查更新后的暗色200%截图及浅色完成组截图。最终流程退出时有1条“仍有对象正在创建”的QQmlEngine销毁警告，保留追踪，不宣称零警告。

边界：真实注销／登录开机、物理透明桌面跨5次维护／3次分钟检查的长时频闪、第二设备同步、macOS未验证。旧固定根启动器不支持新参数，完整包必须同时包含本轮根启动器及CLI；现有固定入口在线升级链尚未验收，发行时不能只更新Qt程序。此前完整原生分类链stage280 Mini菜单失败仍为独立未闭合项。证据在外层tmp/widget-complete-*、widget-startup-native.*；未提交、推送或发布，未修改真实启动项及用户数据库。

## WGT-10C2 单签延展已实现（2026-12-08）

默认悬停、键盘焦点和任务投放只延展当前索引签，名称自然宽度、同高同y、同窗边界内绘制；完整目录保留显式按钮与固定偏好。延展签面复用Entry和已有DropArea，支持点击、右键排序及任务移动。滚动、目录变化、隐藏与禁用清理引用；Esc先关闭单签并回正文，再允许小窗收起。无网络／schema变化。

Windows Qt6.10.3 Release构建、QML lint PASS，最终相关CTest **4/4 PASS（35.84秒）**，含指针、在延展签面投放任务、小窗窗口、分类及几何检查。原生Windows index-tabs专项 **退出码0、无QML警告**，已目视检查浅色紧凑／单签和暗色200%单签PNG，验证Esc和窗口边界。截图与日志外层tmp/widget-single-verified*，初始截图路径无格式及原生Esc失败过程保留，未隐瞒。上轮完整原生分类链stage280 Mini菜单失败仍是独立未闭合项，本次专项通过不代表其修复。未发布、未推送。


## WGT-10C 分类索引签实施（2026-12-08）

已实现统一圆角索引签、名称自动缩略及分类色细边、二级标记；默认44 DIP轨道随字号扩展，悬停同窗覆盖展开（192 DIP随字号，受窗宽限制），不移动正文。支持键盘聚焦展开、Esc返回正文、显式展开、固定展开设备偏好；固定展开才调整正文预留宽度。分类项沿用同一ID、完整路径、上下移动菜单和任务投放目标，拖到目标后展开且拖动中锁定。暂未提供自定义简称字段；其余START-02/WGT-10A/D/E仍为设计，不计入本次实施。

Qt6.10.3 Windows Release 构建、QML lint PASS。最终相关 CTest **5/5 PASS（59.17 秒）**：widget_pointer_ui、widget_workflow、task_workspace、widget_window、category_navigation，新增展开不移动正文的矩形检查，旧名称预算检查适配紧凑轨道／覆盖展开层。首轮失败及修正保留在外层tmp/widget-index-*.log。原生Windows浅色覆盖展开截图已目视检查；原生完整分类链在stage280“禁用Panel后的Mini菜单”失败，期间记录剪贴板重试，因此暗色200%原生截图、完整原生切换／菜单验收保持未通过，不能以offscreen成功替代。未发布或推送。


## 小窗与静默启动需求设计（2026-12-08）

START-02／WGT-10 设计及单代理自审完成，见 [设计契约](design/widget-compact-navigation-and-startup.md)。覆盖开机静默、分类原子排序、任务跨分类拖放、紧凑轨道同窗覆盖展开、分类完成项和暗色快添频闪分层定位。基于本地4.1.3审查，未拉远端；当前已有分类上下移和任务投放能力，设计完善直接拖拽与可发现性。widgetAdd随后台busy禁用是明确风险，未宣称全部频闪根因。仅设计，未实施／未运行新行为测试。

## 4.1.3 Windows 已发布（2026-11-28）

源码及注释标签指向 `908b625ece312030d43de052bda5a645a0514787`。[Windows 正式候选](https://github.com/downdone/daymark/actions/runs/46133533402)完整 CTest **55/55 PASS（551.86 秒）**，额外生命周期 4/4、QML lint、发布工具与目录检查通过；[账号与同步门禁](https://github.com/downdone/daymark/actions/runs/46133533530)通过。

[签名与公开验收](https://github.com/downdone/daymark/actions/runs/46135277172)的 sign、validate、publish、verify-installer、verify-update 全部 PASS。[发行页](https://github.com/downdone/daymark/releases/tag/v4.1.3)已公开 Windows x64 安装包、便携 ZIP、散列和签名更新清单。独立 Windows 环境确认本地 Qt/CRT 来源；真实安装验证运行中取消／确认强关修复、Unicode／空格路径、迁移备份、卸载保留数据。匿名 GitHub **4.0.9→4.1.3** 实际 Qt 自动更新、保存退出重启、持久提交、清理旧 EXE、保留未知／修改文件和合成 SQLite 全部通过，schema 12 不变。项目自签名仍不具有 Windows 公共发布者信任；物理混合 DPI、多屏和 macOS 未实机验证。

### 发布前发现与修复记录

4.1.0 源码和注释标签已公开，Windows 候选 46128180243 在 category_navigation 检查中失败：日历 Loader 退场期间上游数据释放，子项几何绑定读取缺失的 days。账号与同步门禁 46128180292 全部通过。按不可变标签规则以 4.1.1 修复，日历视口在数据撤离时使用空集合，保留原测试断言和时限。修复后 Windows Release 构建及 QML lint PASS，新增上游数据清空的回归覆盖后，calendar_lifecycle、category_navigation、continuous_calendar、calendar_interaction、desktop_rendering、time_input_ui 共 6/6 PASS（40.20 秒）。沙箱内窗口测试无法启动，提升后相同测试全部通过；失败记录保留。4.1.1 正式候选修复了日历错误，但进一步暴露 CatalogPicker 的 matches 被清空及 CalendarCreatePopup 子分类对话框的 workspace 撤离，未签名发布。4.1.2 统一补上空列表和空工作区防护，失去工作区时禁用命令。本地 Release 构建及 QML lint PASS，新增空工作区／空列表检查后，calendar_lifecycle、picker_lifecycle、desktop_rendering、account_access、category_navigation 共 5/5 PASS（42.00 秒）。先主分支完整 CI，成功后再建立标签和发行候选。4.1.2 主分支 Windows CI 55/55 PASS（493.95 秒），账号同步门禁 PASS。标签候选生命周期门禁通过，但完整测试 54/55，qml_startup 在月历退场时调用已撤离的 ScrollPhysics.detach；未发布二进制。4.1.3 将日历卸载改为幂等，并检查两处滚动策略／月历清理方法可用性，生命周期检查重复调用卸载以验证幂等。本地 Release 构建和 QML lint PASS；calendar_lifecycle、qml_startup、desktop_rendering、account_access、category_navigation 共 5/5 PASS（68.47 秒），包含重复卸载检查。最终候选及签名／公开安装升级验收已通过，见本节开头。

## 日常工作流精修实施（2026-11-28）

基线 5ef3c7b（4.0.9），隔离分支 code_pet/daily-workflow。按[验收总表](design/daily-workflow-delivery.md)及[逐项记录](design/daily-workflow-verification.md)推进。已实现共享任务草稿与逐字段／关联组冲突比较、主小窗退出前保存／放弃／继续使用、标签多选草稿、属性摘要和文字保存、长列表自然高度、小窗失焦保护及父子返回、日历日期冲突选择、筛选隐藏新增任务后的查看入口、托盘恢复状态。

Windows 11 / Qt 6.10.3 / MinGW Release 构建、QML lint 通过。完整 CTest **55/55 PASS（530.09 秒）**，包含任务、日历、周期、提醒、对象生命周期、性能、数据、安装及更新。之后最后一批 QML 增量重新构建及 lint 通过，原生主窗冲突完整链零退出码，小窗保存子任务后退出 1/1 PASS（15.45 秒）。截图发现比较面板默认锚点与短文本空白偏大，已修正居中和自然高度，最终 Windows 原生列表复验零退出码、无 QML 警告，已检查居中紧凑比较面板截图。此前专项测试通过，原生列表及小窗中文组字／维护刷新均有零退出码证据。

真实 Qt↔Go 双设备 TLS 联测 **PASS（57.71 秒）**，测试指定 OpenSSL 3.5.7，覆盖凭据、导入、增量推拉、断线队列、冲突、千条导入、周期资料和版本门。当前机器默认 Schannel 在连接阶段握手超时，未进入 HTTP；代理绕过、TLS 1.2 对照未解决。生产后端、证书校验和请求时限未改。测试后端覆盖仅对本地合成测试开放，记录诊断细节；不能声称 Schannel 已修复。

所有运行时改动在当前隔离副本。公开发行／公网安装验收、物理混合 DPI 多屏和首次使用者无讲解观察仍需相应目标环境。此前工作区与原生测试中的失败及修正过程均保留在外层 tmp/workflow-*.log，不覆盖证据。

## 安排与小窗评审落实

TIME-02、UX-37/77。主窗和小窗通过同一摘要展示本轮时段、周期及提醒。指定提醒可以独立于任务日期；相对提醒预览给出设备本地的响铃时间。已有任务可显式保存安排。快速输入与子任务输入按上下文保留会话草稿。窄窗分类标题可直接打开查找，标题点击和副标题拖动分别命中。

Windows 11 / Qt 6.10.3 / MinGW Release 构建及应用、样式 QML lint 通过。本轮分组通过 16 项相关 CTest，含 calendar_service、task_workspace、widget_workflow、widget_pointer_ui、category_navigation、desktop_surfaces、task_list_interaction、picker_lifecycle、qml_startup、contextual_workspace、desktop_rendering、desktop_input_feedback、time_input_ui、unified_tasks、reminders、recurrence_service。224 DIP / 200% 分类点击与查找、草稿返回、显式创建、安排提交、主窗子选择器均有回归覆盖。Windows 原生小窗工作流另行通过，使用隔离资料。物理多屏混合 DPI 和 macOS 尚未实机验证。


## 小窗父子任务、输入与更新启动回归（2026-11-26）

FR-018、UX-37/77、UPD-09。小窗保留原查询范围，范围内的子任务按父 ID 排在父项之后并缩进。范围外的父任务保留名称线索。同级排序沿用现有业务限制。详情的页签切换保留写入门和独立子任务草稿，后台维护不禁用正在输入的字段。Windows 更新恢复与启动的并发由原安装锁串行化，启动器遇到正在运行的应用时保留待更新版本并走既有单实例唤醒。沿用 Qt、现有 task ID、数据库、同步协议及签名更新契约。验收使用隔离资料、IME 预编辑与提交事件、维护窗口和签名更新夹具。
[Apple 层级列表](https://developer.apple.com/design/human-interface-guidelines/outline-views) · [Apple 输入字段](https://developer.apple.com/design/human-interface-guidelines/text-fields)

- Windows 11 / Qt 6.10.3 / MinGW Release 的应用、Windows 启动器与更新器构建通过，应用和样式 QML lint 通过。任务服务、工作区、主窗列表、小窗窗口与指针、工作流、桌面渲染、分类和更新共 **10 项 CTest 通过**。小窗工作流在 Windows 原生窗口上另行通过，模拟 IME 预编辑与提交，确认维护时输入焦点、输入内容和提交按钮状态保持。反馈机器的实际输入法与桌面闪烁待现场复测。
- 本机回环签名夹具确认候选已就绪但尚未提交时，二次启动后原事务可继续提交和清理。用 4.0.4 和 4.0.6 实际 Qt 载荷复验，旧版运行时二次启动保留待更新状态，随后完成交接、清理旧程序并保留合成 SQLite 任务。
- Windows 4.0.7 已发布。MSVC 候选 **55/55 PASS**，用时 517 秒，QML lint 与打包通过。[候选构建](https://github.com/downdone/daymark/actions/runs/45755230111)
- Windows x64 签名安装包及便携包已公开。匿名下载安装、修复与卸载时保留资料均通过。4.0.6→4.0.7 公网在线升级通过，实际 Qt 程序重启后清理旧程序，保留合成 SQLite 任务。安装包 SHA-256 为 `4b87b01b8f25fffd12e714697f3ba749ad9c071c4bbd2da47ce4199b3a870e95`，便携包 SHA-256 为 `2c299ea2991b73e610e73dfdbb3df9a0c2cf5f0845a43381a7792d2783c12199`。[签名与公开验收](https://github.com/downdone/daymark/actions/runs/45757304888) · [发行页](https://github.com/downdone/daymark/releases/tag/v4.0.7)

## 小窗更窄宽度（2026-11-25）

UX-77、UX-09/11、UX-75。设计自审采用 224 逻辑像素正文下限，复用可收起分类栏和同窗查找。标题在窄宽度占整行，工具置下一行，保留原命中区和键盘次序。宽度由当前几何和字号计算，不取决于分类名长短。小窗尺寸沿用现有设备偏好，网络、任务库、同步协议和 Mini/悬浮球尺寸策略不涉及。验证边缘拖动、缩窄后重启、200% 布局和分类查找。

- 本机 Windows Qt 6.10.3 / MinGW Release 构建与 QML lint 通过。小窗流程、窗口集成、桌面渲染和分类导航 **4/4 PASS**，最终长路径夹具额外复验通过。合成资料截图检查了 224 逻辑像素、200% 字号下的标题、工具与分类查找。真实物理多屏和读屏未验证。
- [4.0.6 Windows MSVC 候选](https://github.com/downdone/daymark/actions/runs/45562065866)专项 **4/4 PASS**，完整 CTest **55/55 PASS（502.89 秒）**，QML lint 和打包通过。
- [签名发行、匿名安装与 4.0.4→4.0.6 在线升级](https://github.com/downdone/daymark/actions/runs/45564375000)均通过。重启后清理旧程序，测试 SQLite 资料保留。正式便携包已下载且验证 SHA-256 为 `8cfc46eaf5f098845e5eaae681f1c149048e026ca428e91884a6c7c88252183d`。[发行页](https://github.com/downdone/daymark/releases/tag/v4.0.6)

## 分类名称显示与截断提示（2026-11-25）

UX-77、UX-09/11。4.0.5 按[分类名称显示与截断提示](design/task-cycle-and-cross-surface-consistency.md#分类名称显示与截断提示ux-77ux-0911)自审后实施。分类行优先显示文字，复用截断 Tooltip，小窗采用 128 到 192 逻辑像素的字号驱动分类栏，查找结果按完整路径换行。原有分类服务、同步协议和 schema 12 适用。

- 本机 Qt 6.10.3 / MinGW Release 页面构建及 QML lint 通过。分类导航、桌面界面、桌面渲染、选择器生命周期、任务列表交互和小窗流程六项相关用例分别通过。桌面全链最初在固定时刻采样提示失败，改为以最多 1.8 秒等待实际可见且全文正确；完整用例随后在 89.96 秒通过。该用例 CTest 上限从 90 秒调整至 105 秒，应用探针及断言保持原有完成条件。
- 已人工检查合成数据的 Qt 截图。深色、200% 字号下长名在小窗省略，悬停显示多行完整路径；同窗口查找结果完整换行。真实读屏和物理多屏单独验收，本轮未测试。
- [4.0.5 MSVC 候选](https://github.com/downdone/daymark/actions/runs/45558366858) **53/55**，两个用例在测试假定查找结果必定占两行的同一断言处失败。验收改为等待控件布局稳定，按字体与实际文字宽度决定何时必须换行，同时继续要求全文可见。4.0.5 标签保留为源码快照，4.0.6 合并分类改进和小窗下限调整。

## Windows 4.0.4 的 QML 生命周期修复（2026-11-24）

关联 UX-09、UX-71、UX-78。4.0.3 的[运行时加载候选](https://github.com/downdone/daymark/actions/runs/45346333367)通过桌面渲染，完整测试 **53/54**。账号界面进行主题及字号切换时，独立日历报告读不到度量对象，退出时又报告滚动策略的方法已失效。账号表单互动断言已走完，完整候选未进入签名。

日历时间轴使用数值度量，销毁期间可读取共享主题的字号。滚动策略在受控卸载前解除绑定，对象自然销毁期间随目标失效。保留字号层级、滚动反馈、键盘交互和窗口行为。不涉及网络协议、数据库改动或用户资料迁移。Windows 固定 Qt 6.10.3，从资源加载 Daymark QML，复验日历生命周期、桌面渲染、账号浅深主题和 200% 字号，并验证发布包、公开安装和旧版本升级。

- 本机 Qt 6.10.3 / MinGW Release 应用构建、QML lint、日历生命周期、桌面渲染、滚动反馈和账号界面 **4/4 PASS**。本机测试日志未复现上述 QML 错误。CTest 对涉及用例同时检查程序退出期间输出。
- [正式 MSVC 候选](https://github.com/downdone/daymark/actions/runs/45350360728)专项 **3/3 PASS**，完整 CTest **54/54 PASS（520.99 秒）**，QML lint 和包门禁通过。[首次签名流程](https://github.com/downdone/daymark/actions/runs/45353164187)通过签名及独立 Windows 运行验证。发布前 NSIS 界面探针在「运行 Daymark」复选框显示前点击了完成，脚本因此失败，未上传 Windows 资产。验收脚本改为同时等待完成按钮和复选框，验证已取消勾选后才点击。复用已通过的固定源码和候选。
- [签名和公开安装](https://github.com/downdone/daymark/actions/runs/45354275985)通过，GitHub 已提供安装包及便携包。公开升级探针观察到签名包完成下载和预备，随后因探针仍固定等待 schema 11 中止，4.0.0 起应为 schema 12。修订探针，从对应公开版本的清单核对版本、资产身份及数据库 schema，目标版本使用更新器已接受的签名清单。仅重跑公网升级验收。
- [4.0.0→4.0.4 匿名在线升级](https://github.com/downdone/daymark/actions/runs/45355631477) **PASS**。通过真实应用的自动下载预备、保存退出、重启提交和旧程序清理。SQLite 仍为 schema 12，测试任务和额外资料文件保留。公开安装包和便携包的 SHA-256 分别为 `f5f5a0cfe157a1b962ec8798882d732cfa64ce6c865d054fd4ac4503e46e558a` 和 `4301d28a58151f4dd16ec1a3193c79d7bc7c2592343d1439cd687f7f1b89c162`。[Windows 发行](https://github.com/downdone/daymark/releases/tag/v4.0.4)
- 公网官方服务 HTTPS 就绪复核通过。服务支持 DTO 1/2，周期操作仅在请求 DTO 2 时公布。本次 Windows 标签的服务端源码与已部署版本一致。

## Qt 6.10.3 与 Windows 4.0.3（2026-11-24）

用户授权升级精确 Qt 版本并发行 4.0.3。以原 Windows Server 2022 / MSVC 运行器和既有桌面渲染断言验证 Qt 6.10.3。专项通过后再发布不可变标签，执行全量 Windows 候选、签名、公开安装及从 4.0.0 在线升级。客户端 schema 12 和现有更新 ABI 保持兼容，服务已部署 DTO 2。

- [专项验证](https://github.com/downdone/daymark/actions/runs/45337207096) **3/3 PASS**，包括在原运行器上通过 `desktop_rendering`、日历交互、任务列表。包校验、CRT 布局、SBOM 测试通过。
- [4.0.3 源码](https://github.com/downdone/daymark/releases/tag/v4.0.3)与[账号同步 CI](https://github.com/downdone/daymark/actions/runs/45339281387)通过。[正式 Windows 候选](https://github.com/downdone/daymark/actions/runs/45339281793)为 **53/54**，`desktop_rendering` 跑完场景但仍报告 QML 成员存储为空及属性读取告警。与 4.0.2 相比，这次测试正常以失败码退出，签名、安装及公网升级门仍在等待。
- [渲染对照](https://github.com/downdone/daymark/actions/runs/45343110119)在同一二进制上比较默认环境和从源码加载的行为。单独运行、运行邻近用例后复验均退出 8，设置 `QML_DISABLE_DISK_CACHE=1` 后退出 0。Qt 文档说明此开关会跳过内嵌的预编译 QML 和磁盘缓存。新增手动候选参数，构建时关闭 Daymark QML 的预编译，发布候选继续使用常规运行环境和完整门禁。[Qt 缓存文档](https://doc.qt.io/qt-6.10/qmldiskcache.html)

## 账号任务周期同步（2026-11-24）

FR-015、FR-042，TIME-02／SYNC-07。实现账号任务的同一 ID 周期、跨设备完成记录和兼容门，按[双端契约](design/task-cycle-and-cross-surface-consistency.md#账号周期上线契约)验证。服务端先部署，普通资料仍支持旧客户端。Windows 4.0.2 发布单独验证签名产物及实际在线升级。

- Go 全套通过（含真实 TLS 的 DTO 1/2 读写门）。Windows Qt 6.10.2 Release 构建通过，临时 Go/TLS 和两个独立 Windows 工作区全流程通过，覆盖退出后设置周期、重新登录、跨设备完成和撤销、单条完成记录、旧规则及已有同步回归。
- Windows 任务服务、数据导入、小窗、日历、账号、任务列表通过。工作区测试更新旧版禁用断言后通过，桌面渲染本机通过。正式 Windows 候选及公网更新另由发布流水线验收。
- 公网服务已切换。原资料加密备份、本地副本 schema 5→6、SQLite 快速检查和外键检查均通过，数据行数、资料游标与版本门对比一致。已从 Windows 严格 HTTPS 复核就绪状态及周期能力，未登录生产账号。原资料保留于服务主机供恢复。
- [4.0.2 源码](https://github.com/downdone/daymark/releases/tag/v4.0.2)及[账号同步 CI](https://github.com/downdone/daymark/actions/runs/45307761940)通过。[首次 Windows 候选](https://github.com/downdone/daymark/actions/runs/45307762008)完整 CTest 为 53/54，`desktop_rendering` 在 Windows Server 2022 的 MSVC 构建复现 QML 成员数据告警和 SEGFAULT。依据本机 MinGW 及已通过的账号联测，开始尝试不同 Windows 镜像上的同标签完整候选；签名门槛保持原有设置。
- [Windows Server 2025 复验](https://github.com/downdone/daymark/actions/runs/45311590605)同样为 53/54，在同一渲染场景复现崩溃。4.0.2 保留公开源码，未上传签名程序。
- 固定 4.0.2 源码的 Windows 本地便携预览 **54/54 PASS（518.03 秒）**，SDK 隔离启动、运行库来源和 ZIP 校验均通过。归档 `Daymark-4.0.2-windows-x64-local-20261124-103014.zip` 的 SHA-256 为 `1601f13384bf1acda55ae992f7c1cb1cd4819c21945da8ab4e5ba2be70d6980a`。

## 账号任务周期提示与必更策略（2026-11-24）

FR-015、FR-042，UX-09/11。按[必更与有损迁移设计](design/sync-client-implementation.md#sync-07-补充客户端必更及有损迁移)区分当前服务能力和真正的客户端过旧。优先将账号任务周期改为一行就地提示，保留单次提醒，避免把资料切换当成当前任务的解法。着重验证任务编辑与原有周期选择。

- Windows Release 构建通过，桌面组件、日历、账号和任务列表 CTest 4/4 PASS。Windows 原生任务列表探针全程通过，验证账号资料在已登录和退出登录时均显示周期提示，单次提醒可编辑，本机资料可正常选择重复周期。使用临时测试资料，并检查了实际窗口截图。
- 客户端必更、有损迁移预览及确认已完成设计评审。运行时接入待客户端与服务端提供可验证的兼容版本信息和签名升级目标。当前修改仅验证于本地。

## 4.0.1 本地 Windows 便携包（2026-11-24）

从 v4.0.1 的干净检出构建 Qt 6.10.2 / MinGW x64 本地预览。沿 ADR-024/025 完整执行 CTest、文件与 ZIP 校验和隔离 Qt SDK 的 Windows 原生启动。便携包的数据库版本从对应源码读取，校验拒绝不一致的元数据。没有数据库迁移或同步协议变更，正式发行状态单独记录。

- Release 构建、打包校验回归和完整 CTest **54/54 PASS（518.20 秒）**。部署后的程序通过 SDK 隔离的原生工作区启动，核验了包内 Qt、qwindows 和 SQLite 运行库来源。测试全程使用临时资料。
- 已生成 `Daymark-4.0.1-windows-x64-local-20261124-085719.zip`，逐文件校验及 SHA-256 均通过，归档散列为 `bc5d4470b32f283e9ee4be335aab461f5aaa5f54aa03cf56448dfb11f52b931a`。产物是未签名的本地预览，独立干净机未验收。

## 4.0.1 补丁发行（2026-11-23）

发布 FR-015、FR-042 修复。本次沿用 schema 12、HTTP JSON v1 及现有 Windows 更新 ABI。以 v4.0.0 为公开在线升级基线。原生列表探针在搜索清空后按模型实际恢复条件等待，保留层级断言。源码已公开，Windows 候选未达到签名门禁。

- 本地 Windows Release 构建及 QML lint 通过，针对性 CTest 4/4 PASS，原生 `task_list_interaction` 全程通过。已创建 [v4.0.1 源码发行](https://github.com/downdone/daymark/releases/tag/v4.0.1)，[账号与同步 CI](https://github.com/downdone/daymark/actions/runs/45155992577)通过。
- [首轮正式 Windows 候选](https://github.com/downdone/daymark/actions/runs/45155992625/attempts/1) CTest 53/54，`desktop_rendering` 出现 QML 组件警告并在结束时报告 SEGFAULT，其余用例通过。相同用例本机复验通过。GitHub 对同一源码标签复验一次，所有门禁保留。
- [第二轮正式候选](https://github.com/downdone/daymark/actions/runs/45155992625/attempts/2) 同样为 53/54，`desktop_rendering` 的 QML 成员数据警告与 SEGFAULT 重现。相同顺序的本机三项和使用正式 CI 字体目录的本机渲染测试通过。Qt 6.10.3 包含相关方向的 [QML 垃圾回收修复](https://github.com/qt/qtdeclarative/commit/f2e838e86cefd91577345e093edbbc0bbd1fd6cd)，尚无证据确认 Daymark 崩溃由该缺陷导致。Windows 签名、安装包、便携包及公开更新仍未发布。

## 4.0.0 安排入口回归（2026-11-23）

FR-015、UX-09/11/53。检查退出登录后的账号资料周期提示，以及行内安排的提醒下拉命中和关闭顺序。账号资料需保留原同步队列，单独入口可打开仅本机资料。按 TIME-02 和 UX-53 补充契约后执行临时资料切换、指针及键盘回归。风险是窗口焦点抢占和切换时放弃当前草稿。

FR-042、SYNC-07。按[协议变更与迁移契约](design/sync-client-implementation.md#sync-07-协议变更与迁移)检查能力协商和资料版本门；不兼容时停发并保留冻结队列，兼容的基线恢复要求确认。风险是错误归类导致请求永久拒绝，需用临时双设备验证恢复后仍能发送原修改。

- Windows Qt 6.10.2 Release 的客户端和工作区测试构建通过，共享样式 QML lint 通过。针对性 CTest 6/6 PASS，覆盖提醒下拉越过父面板后的点选、Esc 与草稿、账号确认、小窗、日历和任务工作区。Windows 原生窗口也通过了越界点选和 Esc 的目标场景。完整原生列表探针随后一次在 watchdog 时间内未结束，另一次在搜索清空后恢复任务树的断言失败。macOS、Linux、物理多屏未验证。
- 临时 Go/TLS 与 Qt 双设备联测 PASS。验证退出后从「仅本机资料」设置周期，再登录可找回原账号资料及离线修改；资料协议门测试验证实际 HTTP 426，双设备注入该响应后验证等待复查、继续本机编辑、重放原冻结请求并同步，以及现有备份重建和冲突选择。DTO 1→2 转换和账号周期同步仍未实施。

## 4.0.0 发行与公网服务升级（2026-11-23）

用户授权发布 Windows 版本及升级现有公网服务。客户端数据库 schema 11→12，使用 4.0.0 与完整安装边界。同步协议保留 v1，新任务周期仍仅在本地资料可用。见[发行说明](release-notes-v4.0.0.md)。

- [v4.0.0](https://github.com/downdone/daymark/releases/tag/v4.0.0) 已公开，注释标签指向 `d5dd8cd9e203423b9af964b1dea4893c69cf9626`。源码发行、账号与同步 CI、固定源码 Windows 候选及签名发布均通过。[源码发行 CI](https://github.com/downdone/daymark/actions/runs/45120786219) · [账号与同步 CI](https://github.com/downdone/daymark/actions/runs/45120785958) · [Windows 候选](https://github.com/downdone/daymark/actions/runs/45120786139) · [受保护签名发行](https://github.com/downdone/daymark/actions/runs/45147400821)
- Windows x64 签名安装包与便携包已上传，GitHub SHA256 分别为 `1c79daefb39bb02ff7fa599e641b79a1ebcabe00ed8dc0041e6fc9f47e69b767` 与 `271e2e994f3f544fa3ef048f65da05bbf9e581d1a39913e8927f0c0816b891d1`。匿名下载后实际安装 **3/3 PASS（66.869 秒）**，包括运行中取消或确认关闭、真实启动、迁移到 schema 12、备份、修复和卸载保留资料。跨 ABI 公开自动升级不适用，已按完整安装发布。
- 同源码 Linux x64 服务已上线。先停服生成加密备份和完整归档，再对独立副本执行 schema 3→5 迁移。SQLite `quick_check`、外键检查、既有资料 DTO 1 默认值及实际进程二进制散列均已验证。归档与原资料目录保留在服务器。Nginx 与 Windows 主机外严格 TLS 检查均通过，`/health/ready` 返回 `ok`，v1 能力和 `task.purge` 保留。本次未使用生产用户登录验证。

## TIME-02 / CONS-01 实施（2026-11-23）

按[设计与验收](design/task-cycle-and-cross-surface-consistency.md)执行。客户端已接入小窗全部分类与同级共享排序、统一底色、事务后提交观察、统一安排表单及本地同任务周期。主窗详情、原行编辑、小窗详情和日历新建复用安排草稿及保存逻辑。schema 12 在升级前备份，周期记录进入本地导入导出，更新包标识使用 v12 ABI。旧本地任务循环暂停生成新实例，显式转换仅迁移当前选中的任务，包括完成后若干天的规则。日历事件系列保留独立的日期投影路径。已完成列表按任务列出最近一次有效周期完成，所有轮次可在详情记录中查看。

- Windows Release 全目标构建通过。初次全套 CTest 为 52/54，启动烟测与其 watchdog 都在同一旧周期断言处提前失败。更新断言、接通日历共用安排组件后重新构建，`qml_startup`、`qml_watchdog_late`、`calendar_lifecycle`、`calendar_interaction`、`desktop_surfaces`、`widget_workflow` 针对性复验 6/6。周期、迁移、恢复导入、资料兼容和更新数据探针均通过。相对提醒回归覆盖开始前提醒、准点恢复以及恢复后不重复提示。
- Windows 原生窗口配合 Qt Quick 软件渲染的 `widget_workflow` 通过，覆盖拖到分类、取消安排、提交后刷新、保留未保存草稿及将固定提醒改为相对提醒。默认图形后端的窗口截图正常，探针在已有活动提取候选编辑阶段退出，未覆盖后续拖拽与安排。软件渲染截图中局部图标截切，默认后端对应截图正常。物理拖动、跨屏、macOS/Linux、正式签名发行及跨 ABI 更新未验收。
- Go 迁移 0005 增加资料级 DTO 版本门。Go `go test ./...` 通过，真实本机 TLS 覆盖低于资料协议版本的推送、拉取、回执检查，事务回滚时保留原兼容范围。生产启用新周期的领域事务、DTO 2、Qt journal 映射及两设备同轮冲突验收尚未实现。账号资料拒绝创建或导入新周期，含本地周期历史的资料也会保留在原位置，避免通过 v1 同步时丢失周期事实。

## 下拉列表按屏幕工作区展开（2026-11-23）

UX-53、UX-09/11 与 P-13/16，按[下拉契约](design/repeat-choice-popover.md)去掉共享 ComboBox 的 320 DIP 与宿主窗高上限。验收短列表无空白，长列表可跨宿主边缘完整展开，超过当前显示器工作区才滚动。风险是跨窗焦点与靠近屏边时的位置，使用真实 Windows 后端覆盖。

- Windows Release 构建和共享样式 QML lint 通过。Windows 原生窗口后端验证六项周期预设在 100% / 200% 下无末尾空白、14 项高于 320 DIP 且可在屏幕底部锚点上方一次显示、200 项被限制在工作区内并可用 End 到达末项。Esc 关闭且不提交，Enter 可选中“自定义”并打开参数面板。已检查本地菜单截图 `build/screen-dropdown.dropdown-full.png`。
- CTest `picker_lifecycle`、`contextual_workspace`、`task_list_interaction` 通过。`widget_workflow` 的折叠分类栏拖拽悬停阶段失败，单独复验同样失败，原因待确认。macOS、Linux、物理多屏未验证。

## 安排入口与周期选项列表（2026-11-23）

按用户确认将 TIME-02 的设计收敛为唯一“安排”入口。主窗和小窗共享表单、草稿与校验，小窗用紧凑单列、保留字号和点击区域，详情内可按空间切换为当前页。设计及验收在[同一任务周期与跨界面一致性](design/task-cycle-and-cross-surface-consistency.md)。本切片独立修复 UX-53/P-16 的周期下拉底部空白，检查共享控件在短列表、分组、长列表和 200% 下的高度与可达性。风险是错误限高或延迟创建列表后无法滚动。仅涉及本地呈现。

- Windows / Qt 6.10.2 复现六项周期列表末项下多出 18 个逻辑像素。修复后，按选项实际高度和内边距计算，100% 与 200% 下内容贴合；原生 Windows 后端验证长列表滚动及 End 键可达最后一项。
- Windows Release 构建、共享样式 QML lint 通过。`picker_lifecycle`、`qml_startup`、`contextual_workspace`、`task_list_interaction` **4/4 PASS（93.14 秒）**；最终构建复跑 `picker_lifecycle` **PASS（9.79 秒）**，覆盖实际安排组件中六项周期预设和长列表回归。macOS/Linux 本轮未验证。统一安排入口目前处于设计阶段。

## TIME-02 / CONS-01 分类与时间模型重审（2026-11-23，设计自审完成，尚未实施）

用户反馈3.2.0新分类未显示于小窗、分类两块表面不协调、重复提醒/任务重复混淆及时间入口繁杂；已明确选择**全部分类、可收起、可调整顺序**，并明确周期必须是**同一任务完成本轮、下周期恢复待办、保留完成记录，不生成新任务**。

核查源码：全部catalog在refreshWidgetBrowse已更新，左栏绑定仅首次初始化的widgetShortcuts而非全部集合；背景Theme.sidebar不透明而shell采用panelAlpha。截图每月reminderRepeat和TaskTimingFields.repeat对应不同服务/行为，不能直接称同一字段未同步。Main/WidgetTaskInspector只在打开时复制编辑草稿，列表通知不足以刷新打开的编辑器；保存无条件传显式提醒还会按TaskService合法优先级解除相对提醒关系。旧RecurrenceService真实物化新任务，改变为同taskId需领域生命周期、完成记录、schema迁移和严格双端协议，不能只改UI文案或加轮询。

已完成[十二项详细设计与单代理自审](design/task-cycle-and-cross-surface-consistency.md)：三项安排/提醒/周期共享表单、Qt提交观察与dirty/CAS保护、全部分类共享排序、同任务周期状态/记录、schema12候选及DTO2能力门、旧物化与提醒循环显式转换、规则/SQLite/双设备/QML测试矩阵和分片实施队列。**本轮仅设计与根因审查，未修改运行代码、执行迁移或修复实测；没有构建/CTest新PASS证据，不把3.2.0旧测试当作本方案验收。**未操作个人任务/运行实例、未提交或推送；原有build-request和品牌草案保留。

## 3.2.0 正式发行完成（2026-11-22）

用户要求发布新版。按 SemVer 将小窗分类拖拽、就近编辑、提醒汇总与离线活动提取合并为 3.2.0。源码 `8d1fdab1dba743a84442fa8024c4161fd5376976` 与注释标签对象 `6f5148067a64302db9228e29644bef7f6b1104c6` 已原子推送 main/v3.2.0。任务库 schema 11、HTTP JSON v1、Qt 6.10.2。

- 本地 macOS Release 构建、QML lint、相关 CTest **3/3 PASS（31.64 秒）**及源码发布守卫 **15/15 PASS**。生成的诊断注册表与 107 项同步契约检查通过。主分支 [构建检查](https://github.com/downdone/daymark/actions/runs/44977080398)、[源码发布](https://github.com/downdone/daymark/actions/runs/44977079936) 与[账号/同步 CI](https://github.com/downdone/daymark/actions/runs/44977080297)通过。
- [正式 Windows 候选 44977079868](https://github.com/downdone/daymark/actions/runs/44977079868)使用开源 Qt 6.10.2/MSVC2022。核对原始 JUnit 和日志，完整 CTest **54/54 PASS，零失败、零跳过，544.01 秒**。QML lint、许可和运行库校验、候选打包通过。
- [受保护发行 44981393357](https://github.com/downdone/daymark/actions/runs/44981393357)完成固定指纹签名、独立 Windows 部署、发行前安装验收 **3/3 PASS（79.608 秒）**及资产发布。
- 公开版匿名下载后实际安装 **3/3 PASS（46.535 秒）**。覆盖运行中默认取消、确认关闭后修复、Unicode/空格路径、迁移备份及卸载保留资料。公开安装报告、发行前报告和 GitHub 资产的安装包散列一致。
- **3.1.0 → 3.2.0 在线升级 PASS（18.27 秒）**。真实旧版用生产信任从公开 GitHub 下载，完成 Qt 保存退出、重启与新版提交、清理旧程序，保留合成数据库及用户修改的文件。报告确认 `fixtureOverrides=false`，目标资产和源码身份与发布记录一致。

[GitHub Release 454147110](https://github.com/downdone/daymark/releases/tag/v3.2.0)为最新正式版，7 个资产已上传。

| 资产 | ID / 字节 | SHA256 |
|---|---|---|
| Daymark-3.2.0-windows-x64-setup.exe | 777766680 / 43947248 | `922ee7b131e29aed19e3e0da07bc036fbccd597acc3a74fcb4d89fd3449ddfb4` |
| Daymark-3.2.0-windows-x64.zip | 777766682 / 44847981 | `b78530c79a137c1c04e1a941f902ebe405775cf657297546f703391a6690c247` |
| update-windows-x64.json | 777766777 / 926 | `613a2b58cb0b6aa3fecab03e85bac6f098220ef0d2f318314d8877a6ade4c82c` |

本机证据存于忽略目录 `build/release320-evidence/`。macOS/Linux 发行提供源码。Windows 实机最低系统、物理多屏、混合 DPI 与读屏仍为 UNVERIFIED。项目自签名采用固定指纹策略，Windows 公共发行者信任未建立。

## 小窗任务拖入分类（2026-11-20～21，本地实现与验证完成）

用户要求先拉取最新、实现小窗任务拖到其他分类。工作区初始干净；fetch并ff-only同步main，已是5239475，无新增上游提交。按[小窗最终契约§6](design/widget-unified-workflow.md)实施UX-77-DND/FR-044，版本/schema不变，未操作用户库、提交、推送或发布。

- 任务标题可拖到左侧常用分类，命中轮廓与完整路径反馈，释放才提交。同分类/过期版本/跨资料/失效目标拒绝，悬停不保存、不切当前范围。
- 停留“分类”500ms展开同窗完整分类页，可拖到一级/二级分类；侧栏收起后标题分类按钮同样支持。长目录边缘自动滚动，分类页展示期间保留来源鼠标抓取且停止背景任务区滚动。Esc/无效释放取消，临时选择页关闭，原归属不变。
- WidgetTaskRow记录拖动开始的版本/资料令牌，防重复结束回调；新增WidgetCategoryDropTarget共享常用、完整页及收起入口的命中/反馈。TaskWorkspace预检后调用既有TaskService::edit与Repository/journal事务；父任务联动后代、单独移出子任务解除父子关系，日期/提醒/关注/置顶保留。QML无业务筛选/SQL，无schema/迁移/网络/依赖变化。

Qt6.10.2 macOS Release构建及QML lint PASS、零lint告警。新增真实临时SQLite测试 `widgetCategoryDropIsAtomicAndKeepsTaskProperties` **3/3 PASS（含init/cleanup，95ms）**；覆盖一二级归属、父子联动、子项移出、属性保留、CAS/资料/无效目标/重复提交拒绝，并用子任务UPDATE触发器故障验证整批回滚。

相关CTest **4/4 PASS，84.11秒**：widget_workflow、task_workspace、desktop_surfaces、desktop_task_menu（`build/widget-dnd-tests.log`及`build/macos-release/widget-dnd-tests.xml`），原排序、菜单、分类键盘与草稿等回归保留。首轮UI在 `Widget workflow 23: category hover must open chooser` 失败；将onEntered条件启动改为containsDrag/allowed驱动的计时器后通过，随后补验完整分类滚动及收起入口，没有扩大30秒预算。最后消除过快释放分类入口的闪现并调整提示后，重新构建/lint，Cocoa原生后端完整workflow再次PASS（`build/widget-dnd-native.log`），覆盖上述拖动、两个Esc取消、长目录、浅色100%/深色200%及原编辑/提醒/提取流程；三张拖拽截图已查看。原生探针是QML窗口合成事件，OS activation=false，**物理鼠标/IME/读屏/跨屏与Windows仍UNVERIFIED**，不能冒称真实OS拖放验收。

共享字体/图标守卫PASS（103个QML、47个原创矢量、6个别名）；本轮16个变更文件的220处本地文档链接零断链，git diff --check通过，未发现个人路径/密钥模式、构建产物或用户资料。所有测试使用QTemporaryDir合成资料；既有stash保持不动。

## 小窗综合改进实施（2026-11-15，本地实现与验证完成）

用户认可综合原型后授权最终设计与实现。按REM-02/CAP-02、UX-77修订依次实施：正文稳定的可收起左侧常用分类、完整手动提醒汇总及操作恢复、原位时间标签与小窗就近编辑；用户已确定先离线提取、保留后续AI接口；不接模型或上传输入。沿用Qt6.10.2、统一TaskService/QueryService及本机资料隔离；不恢复NC-01，不修改任务schema，不默认联网或推送。验证使用临时合成资料，依次构建、规则/工作区测试与实际QML探针；原生多屏/读屏/Windows平台结果独立记录。

已实现[最终实施契约](design/widget-unified-workflow.md)：

- 可收起左侧常用分类，统一文件夹/路径语义；侧栏额外占宽，正文尺寸独立记忆，空间不足回退无侧栏；Mini/球的尺寸和恢复保留。收起后仍可进入完整分类搜索/管理。
- 主/小窗共享完整待处理提醒面板，不再截断第11项；自动提示开关与手动查看解耦，支持就近查看、完成、延后10分钟、忽略和撤销最近操作。关闭不确认提醒，操作后保留滚动位置，同一时刻只展开一处手动汇总。
- 小窗任务就近编辑，详情/子任务复用原字段和TaskService；关闭/Esc/来源空白点击先保存，失败保留草稿，完整整理可从更多菜单进入主窗。快速录入时间标签直接展示日历。
- 离线文本拆分、日期/时段/截止及地点提示；候选可改、勾选、就近编辑，确认后在同一Repository事务创建任务/属性/记录/同步journal，错误整批回滚。原文留备注，单时刻/歧义须确认；支持手工确认全天日期范围；不猜时长、不自动加提醒，不把未来任务放入今天。提交期间锁定候选，防止确认内容继续变化。

架构：新增ActivityExtraction、TaskWorkspaceReminders及独立QML分类栏/提醒汇总/任务编辑/提取确认模块，编辑器按需加载。候选协议format=1/source=offline与显式确认命令保留后续provider适配边界；没有新增模型SDK、网络、任务schema或依赖。HIG内容优先、一致性、渐进呈现、用户控制和状态/键盘/200%验收映射均在契约。单代理自审，不冒称独立评审。

验证过程保留：初轮完整CTest为37/42；修复后的完整回归为**41/42 PASS，323.73秒**（`build/widget-final-ctest.log`及`build/macos-release/widget-final-ctest.xml`），唯一失败为QML启动捕获分组Label的height绑定循环，改为FontMetrics稳定计算。另发现并修复原版本可复现的设置退休Loader焦点抢滚动恢复、删除范围提示高度跳动；基线日志`build/widget-baseline-{desktop,list}.log`保留。新侧栏入口标识与旧断言冲突、字体缩放后Mini菜单锚定前尚有尺寸更新，已分别修正入口/键盘路径和打开前刷新尺寸；不延长watchdog预算、不绕过断言。最终Qt6.10.2 Release构建与QML lint通过，零lint告警。修复分组高度循环并补齐全天候选范围/提交锁定后，受影响 `task_workspace / qml_startup / widget_workflow / task_list_interaction` **4/4 PASS，85.32秒**，见 `build/widget-affected-final.log`及`build/macos-release/widget-affected-final.xml`；不将这次4项与前次41项冒称同次42项全通过。新工作区测试包含全天范围确认后真实存储起止日期、未来不入今天。

原生Cocoa `--widget-workflow-smoke --screenshot build/widget-native-final` **PASS**（`build/widget-native-final.log`）：隔离QTemporaryDir合成任务，真实QML窗口/控件上的合成鼠标事件验证失败保存保留→修正保存、手动提醒/延后/撤销/关闭不确认、两候选编辑/批量创建、深色200%与侧栏尺寸恢复。原生小窗、提取、提醒和编辑截图已查看；探针记录OS activation=false，故只声明Cocoa窗口渲染/合成事件通过，**真实OS焦点/物理鼠标、IME、读屏、多屏及Windows为UNVERIFIED**。未触及现有用户任务库/运行实例。

共享字体/图标守卫PASS（102个QML、47个原创矢量、6个别名）；文档375处本地链接零断链，`git diff --check`通过。独立色彩审计脚本未通过：其解析器不支持原版本已存在的 `toggleThumb: dark && highContrast ? accentText : "#ffffff"` 表达式（HEAD对照相同），本轮没有更改色值或放宽守卫；不宣称本次颜色比值审计通过。版本仍3.1.0/schema11。用户随后明确授权提交并推送本轮源码至main、暂不发布版本；提交前增量构建PASS，time_recognition/widget_workflow回归2/2 PASS（6.37秒，build/widget-submit-test.log），复用上述完整与受影响验证。只推main，不创建/推送版本标签、不更改发行请求文件或触发发布工作流。

## 提醒汇总与辅助录入方案（2026-11-15，历史设计阶段）

以下记录为实施前原型，当前源码与验证状态以上方实施记录为准。综合小窗原型修订：左侧可收起常用分类替代顶部常用栏，稳定正文宽度；底部原位录入、就近时间修改、全部待处理提醒及正文内提取确认形成同一流程。两级分类归属、草稿原上下文、未来任务筛选、关闭不确认和撤销保持面板均明确。合成HTML原型验证分类切换/歧义日期修正、12条提醒可达及处理/撤销、候选编辑/部分创建、736/320宽无横向溢出，浏览器无脚本异常；这是原型验证，不是Qt运行功能通过。未改源码或运行用户资料，未构建或执行CTest，未推送。

按用户提供的敬业签三张截图及文字描述，对照3.1.0代码完成[竞品取舍与改进方案](design/reminder-hub-and-assisted-capture-proposal.md)。区分截图可观察事实、用户补充及无法确认的竞品AI机制；现有TIME-01离线识别、UX-69首项到期弹窗和UX-77分类快查均复用，不重复列为新功能。

建议优先REM-02待处理提醒完整汇总、CAP-02时间标签直接修正；后续扩展明确范围/循环，CAP-03长文本活动提取与图片输入保留为候选。设计覆盖现状、功能/UX、模块/接口/协议/存储、草稿事务、隐私与失败/测试矩阵，并记录单代理自审：本地到期提醒汇总不恢复已取消的NC-01公告/消息中心，当前24小时恢复窗口须明示且超过10条全部可达，自动弹窗开关与手动查询须解耦；云AI尚需provider/费用/协议/安全存储与质量阈值评审后才可进入实施。

本轮仅方案与文档入口/进度，无源码/schema/设置/网络或发行变更；未启用模型、上传内容、运行用户库或恢复stash。文档本地链接检查1245项、零断链，git diff --check通过；仅文档变更未运行构建/运行测试，不以设计自审冒称程序验证通过。


更新：2026-11-13。**3.1.0 已发布 / schema11 / HTTP JSON v1 / Qt6.10.2**。当前状态只维护在本页；原始过程、失败及修复保留于[历史记录](PROGRESS-HISTORY.md)。

## 3.1.0 正式发行完成

用户要求发布UPD-09。按SemVer兼容功能递增为3.1.0，旧3.0.2/tag/资产不覆盖；仅Windows正式Qt6.10.2/MSVC。源码`9d329184985d9961e8397c0ba1e43e3d0dca8a21`与注释标签对象`0705954ccea9e06933e8628d5510846643d5834a`已原子推送main/v3.1.0；主分支检查`43399252117`、源码发布`43399252412`、实际Qt↔Go TLS双设备同步`43399252456`全部通过。版本/源码隐私及29项发布守卫、YAML/PowerShell脚本语法通过；发行说明首次缺精确托管范围标记时由守卫拒绝，补齐明确文字后通过，未放宽守卫。下载证据命令曾被PowerShell包装器吞掉-D，改用--dir后下载成功，不是构建/测试重跑。

- 本地3.1.0 Release构建PASS；更新SDK/原生密码校验2/2 PASS（1.16秒）及更新链/安装事务/七分类布局3/3 PASS（56.76秒）。未重复本地完整长链。
- [唯一正式Windows候选43399252469](https://github.com/downdone/daymark/actions/runs/43399252469)：开源Qt6.10.2/MSVC2022编译、完整CTest **53/53 PASS、零失败/跳过，488.23秒**、QML lint、许可/CRT与候选打包全部通过。独立下载JUnit与控制台日志核验，不用作业状态代替测试总数。
- [受保护发行43402696606](https://github.com/downdone/daymark/actions/runs/43402696606)：五宿主固定指纹签名、独立无Qt SDK部署、安装器生成/验签/交互验收及发布全部通过。实际版本3.1.0、两个可见窗口且QML warnings=false；平台HyperVMonitor几何警告保留，不宣称整个进程零警告。发行前真实安装3/3 PASS，80.480秒。
- 同一发行自动并行的**公开安装3/3 PASS，84.900秒**：匿名下载、PE版本和固定pin签名、真实取消保留进程/提交、确认强制关闭并修复、Unicode/空格目录、隔离Qt运行库、静默拒绝、两次修复、schema10→11备份迁移、旧程序清理、卸载保留合成资料，零失败/跳过、无临时目录清理警告。
- **公开3.0.2→3.1.0工具链桥接拒绝PASS，8.557秒**：实际旧生产CLI读取匿名GitHub及编译信任，验签后返回`update.unsupported_capability`，current/旧程序保持原状且未准备新程序；fixtureOverrides=false。**automaticUpgrade=false：本次须完整安装一次，不是自动升级成功**。3.1.0后的兼容工具变更沿版本工具链交付，后续默认继续原真实Qt保存/重启/提交/清理验收。正式与公开安装均显式启用实际取消/确认测试，未动watchdog、断言或信任边界。

[Release 444025280](https://github.com/downdone/daymark/releases/tag/v3.1.0)已作为最新正式版公开，7个资产全部上传；公开安装实测散列与发布报告/API一致：

| 资产 | ID / 字节 | SHA256 |
|---|---|---|
| Daymark-3.1.0-windows-x64-setup.exe | 743095745 / 43843304 | `1def50182783236357f4e7718ba9f093865482cd9413bfebb72d2d83d2aeda8a` |
| Daymark-3.1.0-windows-x64.zip | 743095736 / 44742751 | `ae2b597e1921e7ff511a9653d6ea5f27839d325347414cbe11e36e16dfde63b1` |
| update-windows-x64.json | 743096006 / 926 | `5447277125c13fcc6df0118b70c91f5a928d25e028fbbcd8ffea2b3eaa63c2ba` |

证据保留于本机忽略目录`build/release310-evidence/`、`release310-ci-evidence/`、`release310-publish-evidence/`与`release310-public-installer-proof/`。Linux/macOS按用户要求跳过；物理混合DPI/读屏/最低Windows及长时实机仍UNVERIFIED。无关build-request/品牌草案不提交，不部署或启用生产后台/采集，不操作实际用户任务和进程。项目自签名不建立Windows公共发行者信任，不导入Root证书。

## UPD-09 安装关闭确认、版本工具链与设置入口

以下为实现与本地验证阶段记录；现已随上方3.1.0正式发行，实施期未发布/未推送边界不代表当前发行状态。

用户要求运行中安装可确认强杀、更新器随在线更新升级，并移除主窗更新入口/常规退出组、设置增加账号。按[十二项设计及单代理自审](design/update-toolchain-and-settings.md)分片实施。自动审批最初拒绝原生分派/启动边界变更；用户随后明确授权本方案实现与测试，阻断已解除。未操作实际用户进程/任务，不部署后台、不启用采集、不自动发行或修改3.0.2资产。

已实现：

- 设置新增稳定ID6账号与同步页：身份、同步状态/待传数量、立即同步及进入既有账号窗口；七分类/共享行控件、单活动Loader、键盘与滚动保持。移除普通/折叠侧栏更新按钮，更新仍在关于与帮助；删除常规的退出整组及信号，原托盘退出/关闭保存保护不变。
- NSIS安装工作线程的解包前预检及SDK事务复检；目标应用运行时，静态原生helper通过TaskDialog询问，取消默认/Esc/关闭返回取消。确认后仅结束同安装可信索引的应用/空闲GUI、同用户、持有映像/创建时间校验的进程句柄，并等待退出；job/prepare/launch活动事务拒绝，SDK安装时再次取租约。静默不弹窗/不强杀，取消零结束。新增C816～C819稳定诊断，保留底层错误。
- 固定根入口分派到`update-state/tools/<version-key>`，先验P-256种子签名、索引及EXE散列；CLI保留JSON stdout且只继承两只输出句柄，GUI转交即退出。准备同时验证不可变工具和payload，current共用提交；工具不原地覆盖，保留当前/上一套，历史清理只移除可信且未修改文件，占用延后。Qt交接仍验证管道/PID/创建时间并匹配当前选定CLI映像；不放宽数据schema11/ABI。native-toolchain-v1是显式必需能力，旧3.0.2首次接入需完整安装一次，之后兼容工具变更在线升级；不承诺密码算法/内核破坏性升级无需桥接。

本地Qt6.10.2/MinGW Release构建、QML lint、字体/图标词表、诊断/107schema生成、原生宿主OS导入审计及14项发布守卫通过。后续生成项目自签名NSIS3.13本地候选，未导入Root信任；本地包与正式MSVC发布验收分开。

真实安装向导补验：初轮夹具用变化的文字识别页面导致重复点击，改为内部页窗口身份，并在模态期间禁止底层点击；第二轮暴露实际NSIS问题：页面PRE在UI线程同步nsExec等待helper，而有向导owner的TaskDialog创建需要父线程处理消息，互等且弹窗未呈现。预检移到安装工作线程、bundle解包前执行后，真实取消路径通过；SDK最终租约检查仍保留。随后修正夹具自定义按钮需用TDM_CLICK_BUTTON，以及修复安装会合法生成新install_id的过严断言（仍要求其他所有提交字段相同、取消字节零修改）。新增可选`DAYMARK_INSTALLER_INTERACTIVE_CLOSE=1`真实向导验收，QTemporaryDir合成任务/明确取消运行复选框、不注册快捷方式；首轮创建的测试注册/链接按精确目标清理。失败日志`build/upd09-installer-flow.txt`、`upd09-installer-flow-final.txt`、`upd09-installer-worker-flow.txt`、`upd09-installer-complete.txt`保留，没有延长预算。

签名安装包绑定源码`ea136cde0801d477c76703777d23c5b6d8e17777`，本地`build/upd09-installer-worker/Daymark-3.0.2-windows-x64-setup-local.exe`，SHA256 `e21d87c46138cbea14fab1ca20b72b9e1412823d6ce8dbe2a59b5607a721e5aa`。最终真实完整NSIS验收 **3/3 PASS，47.312秒**（`build/upd09-installer-final-proof.txt`）：默认取消保留进程/提交，确认关闭后修复完成，Unicode/空格目录、固定pin签名及卸载器、隔离运行库Qt启动、合成任务quick_check/内容保留、静默占用拒绝、两次修复、schema10→11备份迁移、旧程序清理和卸载保留资料，临时目录无清理警告。先前48.894秒PASS曾有仅剩租约文件的清理警告；补充卸载提取子进程释放句柄的有界等待，期间后台欢迎页BM_CLICK失效（`upd09-installer-clean.txt`）后，改为仅发向本次向导的BN_CLICKED、不抢桌面焦点，最终通过。旧失败/警告日志均保留，未扩大预算。包仍是MinGW本地候选，非替换正式3.0.2。

分层证据：原生Setup SDK/CNG事务及实际TaskDialog取消通过；确认结束目标实例，另一安装继续运行，活动job拒绝，关闭后修复成功，原有回滚/恢复/资料保留均保留。CNG模块验证根回退、A→B→C工具选择、篡改和上跳拒绝。原生更新链验证字节不同的新CLI被选中、JSON转发、EXE/元数据篡改拒绝、版本原生GUI打开/关闭且应用继续运行。真实Qt/SQLite临时包3.0.2→**测试专用3.0.3**链通过；仓库版本保持3.0.2，不是新发行。最终含版本GUI及许可文件的Qt链复核见下一段。

探针修正记录：首轮相关8项7/8，Setup失败为截图夹具的Win32句柄类型/窗口呈现读取问题，修正后原生TaskDialog与进程链通过；绘制证据改用目标窗口PrintWindow并在测试线程适配DPI，避免桌面遮挡或裁剪。七分类布局后续失败category4中recog/system/backup都被找到，实际是已脱离窗口的退休Loader对象，不是页面同时呈现；只定位仍附着窗口的视觉项后布局及键盘账号路由通过21.36秒。测试版Qt版本参数首次因PowerShell引号、夹具动态路径连接优先级失败，分别修正参数/括号；未改预算或关键断言。首次失败日志均保留于`build/upd09-*`，不伪造首次全通过。

完整本地CTest **53/53 PASS，470.88秒**，见`build/upd09-full.log`和`build/windows-release/upd09-full.xml`。收尾评审补充版本工具的update-licenses复制/校验及可信清理后，重建并重验受影响原生更新/安装/CNG **3/3 PASS，12.07秒**（`upd09-native-final.log`/`upd09-native-final.xml`）；再跑实际Qt/SQLite、签名工具/原生GUI/许可链 **PASS，11.89秒**（`upd09-real-complete.log`/`upd09-real-complete.xml`）。完整53项是许可补充前通过，补充后按影响范围回归，没有重复无关长链，也没有将不同阶段冒称同一次全通过。实际原生确认截图`build/upd09-close-confirm.png`、七分类账号截图`build/windows-release/title-layout-preview.settings-account-*.png`已审查。源码与文档已本地完成，未推送/打tag/发布；当前3.0.2资源不变。Linux/macOS按用户要求跳过，物理读屏/混合DPI与正式MSVC新发行仍UNVERIFIED；本机新NSIS真实链结果见上文。

## 3.0.2 正式发行完成

用户确认完整发行改为3.0.2；3.0.1保留源码快照及失败记录，不覆盖旧标签/资产。SET-02设置六分类、BIZ-01业务后台及TEL-01可选择统计随本次源码交付，通知中心已取消。任务schema11/同步协议不变；没有部署或启用生产后台/采集，客户端统计默认OFF。

- 正式源码 `8e9e35b3ee3246c4df1e8ffa0480aff5f391681c`，注释标签对象 `c737671da9074be52b7bd0bbd45b7b1f6a8cdbdb`。主分支检查 `43348266101`、源码发布 `43348265584`、账号与同步 `43348265906` 均通过，包含真实Qt↔Go TLS双设备联调。
- [Windows候选43348265632](https://github.com/downdone/daymark/actions/runs/43348265632) Qt6.10.2开源Kit/MSVC2022编译、完整CTest **53/53 PASS，503.69秒**、QML lint、许可/CRT与打包守卫通过。标题栏UI6.62秒、单实例0.11秒；明确日志为单实例4/4、0失败/跳过。上一候选单实例的首次失败未再出现，原始原因仍未确定，不能声称修正其底层实现。未放宽预算/断言。
- [受保护发行43351405604](https://github.com/downdone/daymark/actions/runs/43351405604) 签名、独立Windows部署、安装包生成及发布全部通过。清除开发Qt路径后启动两个实际窗口，版本3.0.2、QML warnings=false；原生平台几何警告保留，不宣称整个进程零警告。
- 同一发行自动并行的**公开安装验收PASS，46.832秒，3/3**：匿名下载安装包、固定指纹验签、Unicode/空格路径、真实Qt启动、忙碌拒绝、两次修复、schema10→11备份迁移、旧程序清理、卸载保留资料。**公开3.0.0→3.0.2升级PASS，17.446秒**：正式编译信任/匿名GitHub、自动准备、Qt保存退出/重启、持久提交/运行、新旧运行库审计、旧程序删除、未知/已修改文件及合成SQLite保留，fixtureOverrides=false。使用临时合成资料，未操作真实任务库。

[Release 443722342](https://github.com/downdone/daymark/releases/tag/v3.0.2)共7个正式资产：安装EXE、便携ZIP、两份单包SHA256、汇总校验、更新清单及独立签名。公开安装报告的散列、更新报告的目标asset/source与API身份一致：

| 资产 | ID / 字节 | SHA256 |
|---|---|---|
| Daymark-3.0.2-windows-x64-setup.exe | 741944735 / 43753288 | `b01df2f34673ae8167c644c28cff79bd593924a7c9faea3f35ed52da41b78fd7` |
| Daymark-3.0.2-windows-x64.zip | 741944730 / 44651520 | `8e88455e3a130f37302b9e47c07a3b5edfc1bbb75509457c0fb36fd239ab99ec` |
| update-windows-x64.json | 741944795 / 878 | `2ef4433a41fba44037b992caabe68c452e86b537bfe08dd2390f3881c90f44c5` |

已保存本机忽略证据：`build/settings302-ci-evidence/`、`settings302-deployment-proof/`、`settings302-public-installer-proof/`、`settings302-public-update-proof/`和`settings302-release-assets.json`。所有发布程序沿用户授权项目自签名，不建立Windows公共发布者信任。macOS/Linux按用户要求跳过；物理混合DPI/读屏/最低Windows实机及长期容量仍UNVERIFIED。本轮发行没有恢复通知中心、自动启用采集、部署业务后台或提交无关草案/build-request。

## SET-02 / 3.0.1 设置重组与发布；NC-01取消

用户明确取消通知中心：移除现行设计的客户端通知模块/接口/表、原型及实施切片，保留后台公告管理、任务提醒、更新和账号状态反馈。随后要求重新梳理设置系统、完成新菜单并发布；已有v3.0.0不可复用，用户确认本次3.0.1。先盘点所有偏好及入口、按职责设计/自审，再实现和验证；当前进行中，不改既有发布资产、不启用生产后台/采集。设置重组不改变偏好key或任务schema，重点防止旧探针/入口误路由、偏好丢失及200%可达性回归。

设计与单代理自审见[SET-02](design/settings-information-architecture.md)。六个一级区按常规、任务与提醒、桌面组件、外观、数据与隐私、关于与帮助排序；分类稳定身份与行号分开，原0～3保留、追加4～5。时间识别/提醒集中、数据/统计/日志集中、帮助归关于；形态/背景与窗口/主题分别分组。只活动页创建，偏好key/值不变；账号仍独立。通知原型文件已删除，当前设计不保留客户端通知投递、已读或缓存待办。

3.0.1本地Release构建PASS；相关CTest **5/5 PASS，92.54秒**：原生`title_bar_layout`20.79秒（六分类×四组布局，24组）、`desktop_surfaces`56.61秒（实际键盘/备份保存/帮助与数据路由/滚动恢复）、`time_input_ui`3.14秒、`account_access`11.63秒、`telemetry_privacy`0.34秒。实际浅色100%任务/数据页及深色200%六分类截图已复审，状态与滚动可达，见`build/settings301-focused.log`、`settings301-focused.xml`及title-layout-preview.settings-*.png。Go完整测试/vet、诊断/协议生成、文档链接、UI字体/图标词表与源码隐私PASS；发布元数据15项在正常临时目录权限下PASS（沙箱最初拒绝git init/临时清理，未改测试）。旧色值审计脚本不支持既有toggleThumb常量表达式，未作为新颜色通过证据；本次不改配色。检查发现重试图标名称不在字库，已复用reset；时间预览bold写法改等价Font.Bold。为捕获原生更新测试失败，增加其文件日志输出，不改预算/断言。下一步固定源码和3.0.1标签，运行一次正式Windows候选、签名/安装与3.0.0公开升级验收。未完成发行，不把本地通过写成公开通过。

正式3.0.1源码`3ad1668ca2012b4231915ec31324634ffe885356`及注释标签`daaaeefb78a127efd1650bc973d1b82621019192`已推送。账号与同步CI `43341395521`、源码发布`43341395702`、主分支检查`43341395635`通过；Windows候选`43341395717`编译通过，完整CTest **51/53 PASS，489.15秒**，`title_bar_ui`和`single_instance`失败，未进入签名/二进制发布。标题栏在本机原样复现：设置默认改常规后，旧探针未选择外观就查找惰性标题栏控件；修正为显式选择稳定Appearance ID。单实例在本机原样4/4及CTest通过，CI首轮未捕获Qt断言，原因尚未确定；补充显式stdout/文件输出和失败时上传测试证据，不放宽预算/断言。已公开3.0.1保持源码快照，修复后的新发行号待用户确认，不覆盖标签。

本地修正验证：第一版尝试打开后点击侧栏时，委托尚未创建，选择没有生效；改为打开前通过现有选择函数设置稳定ID，同时拆分控件/草稿/截图失败信息。Release增量构建PASS；原生`title_bar_ui`6.83秒、`title_bar_layout`21.14秒和`single_instance`0.17秒，最终 **3/3 PASS，28.16秒**；`build/settings301-probe-final.log`、`settings301-probe-final.xml`及`single-instance-results.txt`。初次本地复现及未生效的中间修正日志保留。本地单实例4/4不是CI失败根因证据，需新候选的明确日志继续验证。GitHub未盲目重跑，签名/安装/升级流程尚未启动。

## BIZ-01 / TEL-01 本地功能与Windows验证完成

用户确认产品埋点暂不采用OpenTelemetry，沿独立HTTP JSON，保留事件/队列/传输边界，不安装SDK/Collector。按[系统设计](design/daymark-business-platform.md)、[ADR-036](ADR/036-business-admin-and-telemetry.md)单代理实施与自审；[业务运维与隐私指南](../server/BUSINESS.md)、[独立OpenAPI](api/business-v1.openapi.json)已补齐。此分片完成时未部署/推送/发布，管理/统计服务配置默认false，客户端默认OFF，未开启生产采集。通知中心现已取消，原型和设计切片清理见上节。

已实现：独立管理员口令/TOTP/一次性恢复码、停服CLI创建与恢复、角色/CAS/近期MFA/审计；基础用户检索、停用/恢复/撤销会话；公告草稿、受众/有效期、预览发布/定时/撤回。管理仓储端口复用原业务写者并追加migration4，任务schema11和同步DTO不变。客户端强类型埋点、独立有界SQLite队列、持久许可/撤回、账号/服务隔离、默认关闭零统计请求；服务端独立统计写者、白名单/去重/限额/保留/删除、低样本抑制与聚合图表。复用客户端线程/调度，不新增统计常驻服务。统计当前实际采集更新候选就绪，尚未接入所有更新终态，不宣称完整更新成功率。

自审/验证修复：真实浏览器发现`no-referrer`使POST的Origin变为null，改same-origin且继续严格CSRF；本机撤回写入失败保留用户意图；手动重试仍遵守Retry-After；恢复管理员保留角色、轮换所有凭据；公告撤回按撤回时间保留，草稿不会因expire_ms=0被立即清掉；后台密钥/统计库不可用仅关闭相应入口，核心任务继续。账号删除在统计清理失败时保持待完成，跨库意图可重放；没有假称跨库原子事务。收尾初始化闭包返回值编译错误已修正并重新通过服务端检查。

本轮真实证据（2026-11-12，本机合成临时资料）：

- Go完整`go test ./...`、`go vet ./...`、`go mod verify` PASS；管理/MFA/恢复不提权/CAS/审计回滚、业务保留、统计撤回/删除故障、协议schema与HTTP响应均有覆盖。普通Go测试会明确跳过需Qt环境的联调，另按下一项执行。15个选定模块许可/校验和检查PASS。
- Qt6.10.2 Windows Release构建PASS。真实Qt↔Go受信HTTPS双设备最终PASS **62.186秒**（Qt链61.84秒），覆盖默认零统计请求、主动许可、批次发送、撤回和关闭后零发送，以及原有离线/账号隔离/冲突/1000任务导入；日志`build/business-qt-go-final.log`。
- 完整CTest首轮**52/53 PASS，490.92秒**。唯一`update_windows_flow`失败当时GUI测试未捕获具体断言，不能声称已定位原因；签名子事务日志成功。随后带明确文本输出复核原生子项4/4，最终完整该测试**5/5 PASS，18.608秒**，未改超时或更新实现；保留首次`build/business-ctest.log`和`business-full-tests.xml`，复核见`build/business-update-flow-reviewed.txt`。不把复核写成首轮全通过。
- 原生设置最终`title_bar_layout` PASS **19.22秒**；实际截图审查浅色100%采集说明在开关前、未登录禁用、深色200%长状态/重试焦点与滚动可达。截图`build/windows-release/title-layout-preview.telemetry-settings-*.png`，日志`build/business-privacy-ui-test.log`。合成错误状态不冒称远端成功。
- 实际本机Go服务+独立Chrome：MFA登录、Cookie、公告创建/预览/发布、10台合成设备图表、320～1280布局、深色、200%等效视口及Tab导航PASS；`build/business-browser-final.log`与`build/business-*.png`。OpenAPI、诊断生成、许可证、源码隐私及Markdown链接检查PASS。
- 实际维护CLI与临时服务：移走合成目录的admin.key后，管理503、核心readiness和任务能力接口200；还原托管密钥后`--recover-admin`成功轮换凭据，身份ID保持。`build/business-maintenance-result.log` PASS，未操作真实密钥或账号。

边界：macOS/Linux桌面、本轮生产部署、真实用户统计和长期容量/物理读屏/多屏未验证。开发Qt工具的License Service锁警告保留，未绕过许可；正式发行仍须现有开源Qt CI门禁。本地实现不代替生产准入或发布。

## TRASH-01 最近删除的移除与永久删除（3.0.0已发布）

用户授权增加最近删除的彻底删除入口、圆形服务端范围选项及版本发布。设计/单代理自审见[TRASH-01](design/permanent-task-removal.md)。本机移除默认，仅隐藏本机并保留同步事实；服务器范围清除正文、传播终态墓碑。迁移11及服务端migration3追加；旧客户端/旧服务器安全拒绝，已有备份不改写。正式Windows门禁和发行已完成；自动化不修改真实任务库验证。

本地 Qt6.10.2 Windows Release 构建通过；服务端完整 go test 通过。首次完整CTest **51/52 PASS，500.89秒**；失败的更新负例把schema11写死为“未来”，已改为当前schema+1，最终更新/工作区/最近删除用户链 **3/3 PASS，61.02秒**。真实Qt↔Go TLS双设备 **PASS，68.610秒**，包含本机移除不传播及服务端墓碑传播；首轮新测试误用不返回已删除任务的编辑接口，改用最近删除模型，CAS不放宽。补测恢复父任务跳过已永久删除子项；原生确认截图已审查，收紧圆形选择和空错误留白后复验。QML lint返回0，但本地开发Kit工具有License Service锁警告，正式开源Kit另验。迁移10→11只读探针及备份测试通过。普通同步继续用既有v10兼容胶囊，避免无关metadata版本变化阻塞旧服务。

用户复审后按Apple Alerts重做确认弹窗：居中应用图标、短标题/说明、紧凑圆形范围与等宽动作，去掉独立页脚线和空错误留白；范围说明保留两行预算，切换范围不移动按钮。浅深/200%、键盘、能力禁用及最终确认的原生Windows链 **exit0、2个可见窗口、QML warnings=false**；两次原生命令因最终截图文件无扩展名保存失败（交互断言已完成），修正为PNG后通过，未调整超时。最终相关CTest **3/3 PASS，33.32秒**。补充已隐藏提醒历史、旧标题分组清理，以及同时间戳旧父墓碑不能吞掉新子项删除命令的回归。

- 正式源码`c1aa5ec06437caae743551d6f39d1d72afe11646`，注释标签`v3.0.0`对象`aa9f0fa548aaad880e5bf920b673c6f71addeaa0`，已推main。[正式Windows候选](https://github.com/downdone/daymark/actions/runs/43137090218)开源Qt6.10.2/MSVC完整CTest **52/52 PASS，509.63秒**，QML lint/运行库及包守卫通过。
- [受保护发行与公开安装](https://github.com/downdone/daymark/actions/runs/43139610191)全部适用job成功；真实NSIS安装、Unicode/空格路径、已运行拒绝、两次修复、schema10→11迁移/备份、旧程序清理和卸载保留资料 **3/3 PASS，56.363秒**。跨ABI公开自动升级明确**不适用/跳过**，没有冒充通过。2.2.x须完整安装升级。
- [GitHub 3.0.0](https://github.com/downdone/daymark/releases/tag/v3.0.0)公开七项资产，Release `442396523`。安装包asset `737713866`、SHA256 `dd7858c72813483df444a46aabd0876e2fa1715fafd37880f732960db2cfead8`；便携包asset `737713868`、SHA256 `1843d623d0287425a6b82c110fbf2a8244d3bb5ec00301ed74a5f48001441c2d`。仍为项目自签名，不属Windows公共发行者信任。
- 沿用户此前对同一官方服务器的部署授权升级现有服务。先在服务器克隆快照运行新二进制并验证迁移/加密备份，再短暂停服务、一致归档全部data/config/旧二进制并验证归档SQLite，最后原子切换独立发布目录。服务active、server schema3/外键及quick_check通过、二进制散列与本次源码一致。Windows外部HTTPS匿名capabilities **reachable=true/task.purge=true**；备份留服务器，未下载/上传私人任务。本次不是新业务后台部署。

Linux/macOS、物理混合DPI/读屏仍UNVERIFIED；真实用户七组同步队列未由测试代传，需用户运行新客户端同步。删除确认的新视觉与主流程已验，未知其他机器环境不据此声称全部通过。

本地补下载正式便携包在229秒仍为零字节，已停止该下载、未反复重试；不把空文件当本地包。GitHub已发布的正式ZIP及独立Windows公开下载安装证据有效，可从Release下载。BIZ/NC/TEL设计文档链接与格式检查通过；未触发重复构建。

## UPD-08 更新、安装预检与同步修复

用户报告取消后重查、安装运行检测、每天自动检查和底部入口，以及七组修改未同步。只读统计确认第一组为服务端 validation_failed，六组依赖等待。复用现有 SDK/Qt 及同步日志，契约见 [UPD-08](design/update-recovery-and-sync-validation.md)。隐私数据只检查状态、命令类型和字段，未修改用户库。验证更新取消/调度、原生安装租约、SQLite 恢复和 UI。

已实现：自动间隔 24 小时、手动取消后立即重查（保留服务端限流）、外部更新进程存活及创建时间判定、主窗底部更新/重启入口、NSIS 安装前运行预检及 SDK 最终租约保护。同步根因为分类删除后冗余移动已软删除任务；新命令省略等价移动，已拒绝旧日志在事务内保留原记录并重建未发送依赖链。其他校验拒绝显示真实错误，不统一误报需升级。单代理复审通过；schema10/HTTP JSON v1 不变，无新依赖。

Windows Release 构建 PASS；更新流程/安装 SDK/控制器/原生 SDK 首轮均 PASS（更新流程 17.87 秒，安装 SDK 5.79 秒）。最终受影响 CTest **5/5 PASS，31.04 秒**（控制器、标题 UI、标题布局、数据恢复、原生更新 SDK）；真实 Qt↔Go TLS 全链联调 **PASS，54.472 秒**，增加分类内有已软删除任务的删除分类场景。数据恢复夹具首轮因冻结请求缺少必需 hash/preconditions 失败，修正夹具后通过。底部 Ready 入口截图已审查；合成候选不作为公网升级证据。源码 diff 检查 PASS。

本机首轮 NSIS 预处理补验未能执行：原生启动报系统 DLL 重定位错误，未持续重试；后续正式开源Kit和独立Windows实际安装通过见上方TRASH-01，不以SDK测试替代。UPD-08随3.0.0发布。其他机器现场、物理 DPI/读屏与 macOS/Linux 未验；实际用户库只读，七组待传记录须运行修复版后同步才会恢复，未宣称已经传至服务器。

## 2.2.7 开关与首页标题

用户选择绿色启用轨道和任务视图主题色标题，并授权 Windows 发布。按 FR-018、UX-09～11/80、P-13/17，以滑块位置及绿/灰表达开关状态，六个任务视图的标题与侧栏徽标共用浅深主题色，搜索和工具页使用正文色。对照 Apple [Toggles](https://developer.apple.com/design/human-interface-guidelines/toggles) 与 [Color](https://developer.apple.com/design/human-interface-guidelines/color)。沿现有偏好、页面路由和查询，无协议或数据库变化。验证六色映射、浅深对比、200% 字号、标题栏与设置状态，再跑正式 CTest、签名安装和 2.2.6→2.2.7 公开升级。

本地 Windows Release 构建、原生标题布局和设置配色通过。窗口命中、标题栏、选择器 CTest 3/3 通过（15.73 秒），发布守卫 15/15 通过。截图见 `build/release227-preview.*`。

- 正式源码 `54dded6a2ad392441f5f2cf7642cf7ccb23a23d9`，注释标签对象 `466d23fd036e550f56f0cad8fe478fd43dc9581a`。[正式 Windows 候选](https://github.com/downdone/daymark/actions/runs/42784611656) CTest 52/52（500.33 秒），QML lint、运行库与包结构通过。
- [受保护发布](https://github.com/downdone/daymark/actions/runs/42787478710)首次独立 Windows 冒烟进程提前退出，日志未报告具体断言。本机同入口通过，复验只重跑失败作业并复用原签名候选。独立部署、签名发布、匿名公网安装和从 2.2.6 在线升级均通过。
- GitHub Release `440117273` 已公开七项资产，含签名更新清单。[Windows 安装包](https://github.com/downdone/daymark/releases/download/v2.2.7/Daymark-2.2.7-windows-x64-setup.exe) `730803172`，SHA-256 `04390652d1e883013f53b44adc3db31fcae915173cbbd5bccee9a83bc96a027b`。[便携包](https://github.com/downdone/daymark/releases/download/v2.2.7/Daymark-2.2.7-windows-x64.zip) `730803160`，SHA-256 `ccd8824f2aa2f5d00573ee53756905bd291c649e523baa57127cb049978d9190`。

## UI-81 开关与首页颜色

按 FR-018、UX-09～11 和 P-13/17，对照用户提供的 macOS 提醒事项截图及 Apple [Color](https://developer.apple.com/design/human-interface-guidelines/color)、[Toggles](https://developer.apple.com/design/human-interface-guidelines/toggles) 指南。开关开启用操作蓝体系，关闭用中性轨道，滑块位置独立表达状态。首页五个对应智能列表分别用清蓝、暖红、中性灰、橙色、蓝灰。Daymark 收集箱保留紫色；颜色落在图标徽标，选中底、焦点和计数各自表达状态。色值按浅深和小图标对比度定义。沿现有偏好和查询契约，无网络或数据库改动。构建后检查浅深、200% 字号和实际设置流程。

Windows Release 构建、原生标题与设置布局、原生品牌截图均通过。CTest 的标题栏交互与选择器生命周期 2/2 通过（14.83 秒）。复审浅色首页、浅色开关和深色 200% 首页。静态色值计算中徽标与图标对比最低 3.98:1，开启轨道与滑块最低 3.65:1。证据见 `build/reminders-colors*`。

## UI-81 标题栏与设置反馈

按 FR-018/039、UX-09～11/79/80、P-13/15/17 收束视觉反馈。窗口按钮的反馈独立于原生命中区，随共同标题轴居中，限制为 28 DIP 高。设置下拉值使用轻填充，焦点和高对比显示边界；开关整行可点击，反馈集中到开关轨道。按 HIG 的层级、反馈和一致性评审。沿现有命令、设置与存储，无协议或数据库变化。用原生标题栏流程和设置布局检查浅深、键盘、缩放、尺寸与状态。

Windows Release 构建通过。原生标题栏流程通过并捕获悬停红底，验证 36×28 DIP 反馈与原命中槽同轴。窗口命中、标题与设置布局、选择器生命周期 CTest 3/3 通过（26.45 秒）。复审浅色设置截图，记录见 `build/ui-feedback*` 和 `build/windows-release/title-layout-preview.*`。

## 2.2.5 Windows 发布候选

用户授权发布 UI-81。现有功能的兼容视觉调整使用补丁版本，候选覆盖主窗、现有详情、设置、账号外观和桌面三形态。正式构建及公开安装、2.2.4→2.2.5 在线升级由现有 Windows 流水线验证。

[Windows 候选](https://github.com/downdone/daymark/actions/runs/42749403733)编译通过，CTest 51/52。融合标题栏的品牌、标题、动作和系统按钮未对齐，`title_bar_ui` 阻断发布。v2.2.5 保留源码标签和发行记录。

## 2.2.6 Windows 发布

用户追加桌面外观精修，后续候选为 2.2.6。按 UX-09～13/75/77 及 HIG 的布局、颜色层级，三形态共用单层中性外壳，小窗收束边线、Mini 取消胶囊式曲率、球以品牌色图形做识别。实体绘制收进现有原生裁剪区，保留裁剪区、窗口事务与命令路由。重点验证圆角像素、菜单完整可见、原生拖动和标题共同轴。沿现有协议和数据库。

2.2.6 本地 Windows Release 构建通过。标题栏原生流程、标题布局、指针和渲染 4/4 通过（43.96 秒）。Windows 原生抗锯齿及帧事务专项通过（8.894 秒），验证 Mini 圆角像素位于实际裁剪区内，按钮位于条内，切换不改变画布。原生桌面全链通过（67.503 秒，无 QML 警告）。记录见 `build/desktop-polish*`。

- 发布源码 `5ca53191e697fd9086d04c6ddd6a46865560b8fc`，注释标签对象 `c7fa5b1c4b0f22ec5c48bd9a1dd8f0bf6b5217ef`。[正式 Windows 候选](https://github.com/downdone/daymark/actions/runs/42777325730) CTest 52/52（482.99 秒），包括原生标题栏回归，QML lint、运行库与包结构通过。
- [受保护发布与公开验收](https://github.com/downdone/daymark/actions/runs/42780317348)通过签名、独立 Windows 部署、匿名公网安装和从 2.2.4 在线升级。GitHub Release `440068974` 已公开 7 项资产，含更新清单及签名。
- [Windows 安装包](https://github.com/downdone/daymark/releases/download/v2.2.6/Daymark-2.2.6-windows-x64-setup.exe) `730641787`，SHA-256 `e8fb5490d5b15f4be85984c1ee5f1dc100f96eb6cc184a2bec984b6e8aebc980`。[Windows 便携包](https://github.com/downdone/daymark/releases/download/v2.2.6/Daymark-2.2.6-windows-x64.zip) `730641792`，SHA-256 `8f79c37a3526d5366a2ea4c25d208cc402e3e5c05fde7487876fa5830cacf83e`。
- 采用项目固定指纹自签名。macOS、Linux、物理混合 DPI 多屏和读屏未在本轮验证。四色流光为独立配色样稿。

## UI-81 桌面三形态复审

以 [HIG Color](https://developer.apple.com/design/human-interface-guidelines/color) 和 [Layout](https://developer.apple.com/design/human-interface-guidelines/layout) 的层级与一致性为依据，将主窗的中性表面、文字轴与状态规则延伸到小窗、Mini 和悬浮球。关联 UX-09～13、UX-75、UX-77。小窗的分类为中性选择、任务使用浅分隔，Mini 保持单一表面，球保留既定品牌蓝及清晰焦点；三形态共用字号与状态角色。评审保留已有窗口画布、形态动画、输入掩码、透明度、菜单锚定和任务入口。无协议或数据库变化。重点检查 200% 文字、键盘、菜单与收球时的原生边界。

实现后复审了浅色 Mini、深色小窗、品牌球以及深色 200% 分类选择截图。Windows Release 构建 PASS。Windows 原生窗口的 `desktop_surfaces` 长链通过，71.660 秒，无 QML 警告，覆盖分类、快加、菜单回退窗口、两两切换和 200% 字号。离屏 `widget_pointer_ui` 与 `desktop_rendering` 2/2 通过，13.61 秒。截图与结果保存在 `build/desktop-ui-*`。物理混合 DPI、读屏与 macOS 实机仍为 UNVERIFIED。

## UI-81 任务表面复审

用户确认吸收 macOS 提醒事项截图的视觉原则后实施。对照截图中的连续正文、由轻到重的边界、标题与动作轴、原行编辑和附着详情。范围为共享语义色、任务与导航状态、快加、现有详情和桌面组件。按 HIG 的 Color、Lists and tables、Popovers 及 P-13/15/17 验收浅深色、增强对比、键盘、长列表与字体缩放。主要风险为误把列表索引作为选择、失去键盘反馈或影响原有保存与菜单焦点。沿现有任务身份与命令，不涉及协议和数据库。

实现将列表索引与用户选择分开。浏览、悬停和原位编辑共用列表底，悬停露出原行操作，键盘位置使用独立边界。相邻普通任务使用文字轴细线，组尾和编辑或选中边缘省略重复线。详情打开后高亮对应的详情入口，置顶和关注图标对齐任务首行。主窗快加、搜索和小窗快加使用轻填充和独立焦点边界。分类、智能范围、设置导航采用中性选中底色。宽窗普通任务范围把计数提至页头，今天和搜索保留已有辅助信息，窄窗计数在页脚。详情组线使用独立色，沿既有弹窗、字段与保存流程。

Windows Release 构建通过。首轮任务列表离屏全链 27.229 秒并生成浅深色、200% 和高对比截图。标题栏、详情、桌面链 3/3 通过（90.11 秒，build/reminders-surface-tests.xml）。最终候选 Windows 原生任务列表长链 37.418 秒退出 0，2 窗且无 QML 警告，覆盖悬停只显操作、编辑共底、键盘、草稿、菜单及弹窗锚点。最终标题栏和设置布局 1/1 通过（16.75 秒，build/reminders-final-title.xml）。人工复审最终原生列表和详情截图（build/reminders-final.png.ux37-*）。物理混合 DPI、读屏、IME 与 macOS 实机另行验收。

## UI-81 界面焕新（已实现，验证边界如下）

2026-11-10用户授权将已确认设计应用到现有版本。按设计§8.10/8.11与技术契约实施：共享颜色/文字/圆角 → 主窗导航/任务/紧凑详情与选择器 → 桌面三形态/账号/设置 → 受影响原生交互与截图检查。保留原入口、保存门、窗口边框/菜单合成事务及业务规则；不改协议、schema、账号API，不发布。HIG内容优先、一致性、就近编辑、可恢复操作映射UX-09～13/57/79/80。风险为大字布局、图标与热区混淆、弹层限高及原选择/草稿焦点回归；每片构建并用临时库验证，Mac/物理DPI/读屏证据单列。

实现：DesignTokens/Theme统一中性浅深表面、操作蓝、语义色、分角色字号、图形/完成圈和r4/6/8；主窗侧栏232 DIP、智能卡自然紧凑、任务14/备注14；小窗标题15，Mini同源，球为蓝底白色批准母版并保留可见焦点。账号/设置标题22与共享字段/分组接入。详情保持原420上限和同一会话；日期/内置选择器、分类搜索/父任务和短确认框随内容限高。分类行使用真实FontMetrics；分段按钮随文字自然增高。截图发现44 DIP标签列导致“结束重复”断行，最终统一56 DIP；父任务值左对齐、双行小窗完成圈对齐首行。另修tooltip销毁时的可空来源读取。没有新模型、渲染层、数据库或网络请求。

本地Release构建PASS。首批受影响18项17 PASS/1 FAIL：desktop_surfaces停在旧“卡片圆角必须小于弹窗”断言；按已批准的同为r8关系修订，保留菜单分组/实体等断言。精修后8/8 PASS（154.02s，build/ui81-final.xml）；截图对齐修订后contextual_workspace/task_list_interaction 2/2 PASS（44.32s，ui81-alignment.xml）。新增picker_lifecycle验证两项、搜索空结果、20项、200%和关闭，PASS。未变职责的窗口/生命周期、日历生命周期、拖动、菜单、输入反馈、性能等沿首批成功证据；不是52项发布全通过。218份文档链接及diff空白检查PASS。

Windows原生：最终就近详情83阶段链退出0，主窗/重复/日期/窄窗/200%/设置截图复审；原生WidgetWindow Qt Test 35 PASS/1 SKIP（仅headless专用项）；账号registration及brand链退出0、3窗/warnings=false，浅色账号/品牌、深色200%、球截图复审。主体/卡片辅助/主按钮静态对比分别16.10/15.22、5.31/6.18、5.55/7.93，字段边界3.15/3.59，球5.55/5.92（浅/深）。测试均临时合成库，未启动真实资料。

Windows桌面长链收尾通过。最初stage32的命令缺少既有回退变量，实际上进入了阻塞式系统菜单循环。按[菜单验收入口](design/desktop-menu-anchoring.md)在Qt创建前设回退变量后通过stage32。后续一次stage45未显示长分类提示，补充悬停、锚点和焦点诊断后两轮通过，未放宽断言。stage151原断言取稳定画布中心，现等待球帧提交并验真实球心、圆角外及区域边界。tooltip在来源销毁时按可空高度计算。最终Windows全链69.798s、退出0、3窗、无QML警告，包含形态切换、菜单层级/关闭、任务删除撤销、提醒及分类。Win32系统任务菜单专项8.403s、自绘回退专项19.552s，均退出0并通过实际窗口层级与命中任务检查。自动事件不代替物理IME、混合DPI/多屏、读屏或Mac验收。

最终二进制的桌面与输入反馈离屏回归 2/2 PASS（78.10s，build/ui81-menu-final.xml）。本地构建指纹见build/ui81-source-manifest.json。Windows证据为ui81-native-verified.err.log及同名PNG、ui81-windows-system-menu.err.log、ui81-windows-fallback-menu.err.log、ui81-final-context.png*、ui81-native-registration.png*、ui81-native-brand.png*及ui81-native-widget.txt。首轮详情末图命令缺PNG扩展名的记录保留，修正后原生详情退出0。

## UI-81 / ACCOUNT-01 界面与账号焕新（设计基线）

当前范围再收敛：仅在设计稿内基于现有实现，全面参考macOS统一风格，不做大的交互改动。核对Main/WidgetWindow/AccountWindow/SettingsDialog，校正智能范围原顺序、工具栏搜索、主窗常驻快加、分类新增和底部职责、小窗添加入口及原账号服务选择；移除未接入客户端的账号管理页草案。增加原设置四分类的视觉对照，统一各窗口的表面、字级、图形、圆角、字段与状态。见[全局§8.11](design/daymark-interface-refresh.md#811-现有实现上的全局风格统一)；技术设计同步限定为现有模块视觉接入，Qt/业务/协议/schema不变。

最终设计稿25项风格/原入口检查与12项小弹窗检查，共37项PASS，含主窗搜索/Esc、快加连续录入、完成范围无快加、小窗添加/空Esc、Mini/球入口、账号服务两选项/注册、设置四分类/备份位置、浅深同源、320四场景、粗指针与窗口边界。人工复审主窗/详情/桌面/账号/设置截图；统一表面时曾使球的白色母版在浅底难辨，已恢复专用品牌蓝底，并加深色图形对比≥4.5检查。宿主Lucide仍不在无界面截图中，不宣称图标实际像素全验。

静态候选色对：正文16.10/15.22、卡片辅助5.04/5.99、主按钮5.55/7.93、输入轮廓3.65/5.24（浅/深）。工程构建no work；既有task_service 1/1 PASS（1.66s），218份文档链接/diff空白检查通过。本轮单代理自审；未复跑与视觉无关的完整测试。当前原型SHA-256 `7505d7b5e3b5da452f27263f4bee712e9a60c162410982a973bdce4ce5906f33`。日历四尺度/完整选择器未由该稿重绘为交互原型；继续以原代码为基线，正式Qt/原生帧/物理IME/DPI/读屏仍未验证。

以下为前轮记录；现行全局边界与颜色以§8.11为准，详情承载以§8.10为准。

当前修订：用户进一步明确窗口直接沿用现有实现，只在当前基础上优化、不做大面板。前稿宽窗停靠/窄窗大面积覆盖已撤回，按现有Main.editor小弹窗精修；保留原来源定位、夹紧、移动、显式展开、选择器及保存链。原型和技术设计同步取消详情占列/正文inert，验证重点为打开不重排正文、自然高度、窄窗夹紧、外点/Esc和保稿。此次仍不改Qt源码/协议/schema。

本次小弹窗12项专项PASS：正文宽度/标题起点不变、实体边框和轻阴影、原字段、自然展开、外点关闭、换任务身份、Esc回来源、非法标题保留、320窄窗夹紧、长内容限高滚动、粗指针关闭44×44、关闭后正文恢复。浅色宽窗/深色窄窗截图复审通过；图标仍依赖宿主Lucide，未宣称其静态像素已验收。旧84项中的停靠/覆盖几何断言已被新要求替代，不作为当前全部通过证据。工程构建no work，既有task_service 1/1 PASS（1.30s），218份文档链接/diff空白检查通过。本次承载纠正为主代理自审，前轮独立评审用于复用既有业务与选择器约束。当前原型SHA-256 `0eb56fae89e045ade8427ebc12a562aff2f84cc7d037ba89faf33bc8c427259e`；正式Qt/原生弹窗未修改，平台边界保持原状态。

以下为前轮过程记录；当前承载只认现有小弹窗，原停靠/覆盖候选及其几何证据不再约束实现。

本轮2026-11-10按用户最新要求收敛详情/选择器：参考现有Main/TaskTimingFields/TaskDetailsFields/TaskInspectorPicker及合成截图，结合macOS做紧凑排版；取消新增的开始/截止平行模型候选，保留「时间、提醒、时段、重复」和原组织/关系字段。独立agent只读核对现有组件及不可变行为。已补[详情§8.10](design/daymark-interface-refresh.md#810-详情收敛到已有实现)、[完整技术设计/全局评审](design/daymark-interface-refresh-technical.md)；只改原型与文档，不新增Qt/协议/schema或账号恢复服务。当前验证完成后记录于下段，旧尺寸/字段候选按§8.10覆盖。

最终原型检查：35项原交互、18项密度/实体菜单、17项形状/状态、14项详情，共84项PASS。详情专项覆盖原字段顺序、时间/时段分别可读、指定提醒与时段提前提醒分开、移除基准/撤销、非法时段/空标题阻止离开、窄窗及粗指针；关闭按钮热区44×44。宽窗实测详情302×558、自然内容328高；字体/模拟DPR 1/1.25/1.5/2、保稿与320三场景核对通过。浅深与窄窗截图人工复审，宿主Lucide不在无界面截图中，图标像素仍不计PASS。检查器一度以展开内容检查折叠摘要预算、以及宽度切换后未等ResizeObserver而读到旧几何，已修正状态前提/等待两帧，未放宽阈值。最后移除废弃截止候选和重复计算后，14项受影响检查再通过，其余无关成功证据复用。

独立agent终审：收敛到已有组件、单编辑会话、异步保存/导航、原时间语义、能力回退与无新schema符合要求，无阻断；已澄清日期点击写草稿/未选择返回不变，以及账号恢复属于后续队列。全局自审覆盖主窗/弹层/列表日历/四形态/账号/性能；技术方案可分切片实施，产品实现与原生验收不提前标完成。工程构建no work，既有task_service 1/1 PASS（3.41s）；218份文档本地链接与diff空白检查通过。当前原型SHA-256 `8a5f629b53d0900431052344f374c394e4dedc98446509a6652a8a6db9bc95e3`。物理IME、混合DPI、读屏、Mac、Qt新界面及实际账号管理链保持UNVERIFIED。

以下为此前设计过程记录，当前详情范围、字段和候选以§8.10及技术设计为准。

本轮按用户反馈重新提取提醒事项的形态/细节，由既有授权设计agent只读交叉评审。发现通用r8泄漏到26～28高短控件、任务行嵌套圆底、以及停靠详情仍套着带箭头圆卡三项实质问题。原型按形状职责重构并回归；这轮不改Qt/数据库/网络，来源观察/官方规则/自主值分别记录，不能把单个macOS版本归结为统一小圆角。

2026-11-10收尾复审：独立设计agent核对§8.9与原型，未发现阻断项；来源事实/自主参数、角色圆角、真停靠详情与菜单自然尺寸一致。结论仅覆盖本轮提取与设计稿一致性，不将整体UI队列标为完成。原型仍为下列同一SHA，复用70项及字体/密度证据；本次只补评审记录，没有新增产品源码改动。

重新提取结果见[设计§8.9](design/daymark-interface-refresh.md)：21类元素分别记录截图事实、官方原则与Daymark决定。参考首卡图像半径约20/高度120，仅作相对曲率观察；候选卡片r8/H52、短按钮/行r3、字段r4、菜单r6，圆球/完成圈保留圆形。修正为真正整栏详情，无内缩卡片/箭头/投影；标准内容自然高度284，宿主262×558是停靠容器，不能再混称大弹窗。标题旁只保留一个关注入口，标签改为紧凑状态项，选择与编辑不再叠多层底色。深色表面改为中性炭灰；菜单宽度按内容176～320/视口预算计算，短样例176×149。完成/计划范围转收集箱新建时明确提示目的地，空草稿退出不插入任务。

当前原型 **35项交互 + 18项密度/菜单 + 17项形状/状态 = 70项检查PASS**；另核对实际字体、排版切换保稿、模拟DPR 1/1.25/1.5/2、320三场景、粗指针44/输入16。菜单5/4/2可见项高度149/123/62，长标签增长至宽度上限，长菜单按工作区限高滚动。实际鼠标右键/命令、长标题与两个头部控制不重叠通过。浅深截图人工复审通过；无宿主Lucide的截图不算图标像素验收。静态色对：正文15.48/14.73、卡片辅助4.82/5.31、输入边界3.37/4.98、焦点对选中底5.13/5.19。检查器先有模板内正则转义问题、后有调用漏传路径，均修正检查方式后通过，不放宽产品阈值。工程构建no work，既有`task_service` 1/1 PASS（1.50s），不代表新Qt界面实现。物理DPI、读屏、Mac、原生菜单/合成、完整日历/账号仍未验证。当前原型SHA-256 `3cf2ff277fac719c59b73d9ef34eb81cb5060048bef76297d425c50603de9f84`。以下为前轮过程记录，尺寸/形状以§8.9为准。

前轮菜单自然高度澄清：该轮仅分析与补契约，未改原型/Qt源码。只读Chromium测得同一菜单5项149、隐藏一项123、多选2项62，菜单无显式height且min-height为0；194×149不是固定尺寸。规范补充自然高度求和/工作区限高、隐藏与禁用的区别、有效分隔及宽度测量。正式QML命令菜单已按可见项求和；分类选择器仍至少220且按原始options而非搜索matches计算，这是后续改造中造成空白的具体来源。详见[§8.8](design/daymark-interface-refresh.md)。

本轮按用户「最终对标macOS、实用优先」复审：保留分层字级，区分单行/双行任务和命令菜单/属性编辑；收紧导航、顶区与表单的重复留白，补可操作的实体紧凑任务菜单。当前为设计原型切片；Qt原生菜单继续服从既有平台链路，正式代码/数据库/网络不变。风险与验收重点为文字可读、选中不改行高、菜单正确任务/集合、键盘/退出/保稿、窄窗及粗指针，不将小尺寸当作整体完成证据。

最终实用密度见[设计§8.8](design/daymark-interface-refresh.md)：页面26/计数24、账号22、详情17、任务14、导航/菜单13、辅助12。导航204～248（1008主窗实测232）、智能卡52、顶区40；无摘要行36、带摘要40，编辑自然增高，粗指针44起。移除重复详情头，任务名与关闭共用网格并独立留槽，长标题不覆盖关闭；详情标准样例由上一轮394收敛到 **256×338**。主窗保留稳定任务视口，压缩的是局部无效留白，不按任务数量改变整窗。

新增可操作实体菜单，单项样例约 **194×149**、13字级/26行、4外缘；右键和Shift+F10/Menu键同源，单项/多选集合分开，外部目标先选对任务。支持详情、改名、安排、关注、完成/恢复及原型撤销；方向键/Home/End、Esc/Tab、空白右键、非法草稿、窗口resize和上层实体分别处理。原型不是系统原生菜单/真实事务，生产仍由既有平台端口接入，不替代完整父子/删除/置顶验收。

最终 **35项原有交互 + 18项密度/菜单 = 53项原型检查通过**，包括实际鼠标右键首次打开、实际点击正确命令、长标题与关闭不重叠、实体背景、边缘夹紧和粗指针。独立字级/实际字体、模拟DPR 1/1.25/1.5/2、保稿及320三场景仍通过。触控模拟切换引发正常resize关菜单，检查器一度未等待布局即打开而误判热区；改为等待两帧后重开，并增加菜单确实打开断言，未放宽阈值或取消生产resize关闭规则。源码无变化，构建no work，既有 `task_service` 1/1 PASS（1.33s）；均不冒充新Qt界面验收。本轮单代理自审完成，常用密度规范可作实施输入；Mac实机、原生合成及完整UI队列保留原边界。当前原型SHA-256 `e5a0c5d9d7bc43c79df7c9fb533804cd9f8e98da1356f952542153a8a0ffbb3d`，以下为前轮记录。

字体专项：按用户反馈拆分显示缩放、截图倍率、字体度量和区域字级，见[设计 §8.6](design/daymark-interface-refresh.md)。只读测得两屏2560×1600/150%、2560×1440/125%，Windows辅助文字100%；未读取真实资料库，不能据此推定Daymark内部文字偏好或宿主缩放。官方macOS字级表、Windows 14/20与Qt6.10逻辑坐标已核对，修正把截图字形像素直接当字号的推断。当前轮只改设计稿和契约，正式Qt字号/偏好不变。

校准稿已调整主标题36→28、计数32→28、详情19→17、小窗17→15、账号32→24、导航14→13；任务14和辅助12保持，行高/留白分角色收敛。CDP实际字体证实上一稿元数据为Segoe UI Variable/微软雅黑UI混排，校准稿与正式版的Windows字体家族对齐为微软雅黑UI，Mac仍走系统字体。提供同一任务的两种排版对照，切换不重建输入；两行任务实测49→40、卡片60→56、工具栏48→44。

用户追加弹窗巨大问题，按[设计 §8.7](design/daymark-interface-refresh.md)分任务详情、分类/标签、日期、时间/提醒、时段、新建/改名、确认七类收敛职责/自然尺寸。原型详情已变为已设值摘要、意图展开、紧凑备注/标签与属性控件，标准样例实测256×394；截止/重复折叠仍呈现已设值。源码检查发现既有选择器的固定基础/最小尺寸和文字比例乘宽高，后续Qt实现须逐类替换预算；本轮未冒称其他弹出层已完成。

前轮原型 **35项交互回归通过**，新增紧凑详情摘要、展开不移位、高级值折叠可读和原行安排直接定位；另通过实际字体来源/字级前后测量、排版切换保留草稿、320px三场景、模拟DPR 1/1.25/1.5/2保持逻辑坐标、粗指针44热区/16输入。测量脚本首轮账号标题定位错误已修正，不算产品缺陷。无产品源码变更，`daymark`构建为no work；既有 `task_service` 1/1 PASS（1.53s），仅作基线。217份文档链接及diff空白校验通过。物理跨屏拖动、Mac字形、读屏、原生弹层及正式200%界面保持未验证。前轮原型SHA-256 `2baa8177e0a1b426811d80a74768770f75171e12265ad52a17406cb2c6ee5922`；下方31项及其哈希为更早记录。

本轮继续深度精修，独立设计 agent 只读交叉评审。新增[设计契约 §8.3～8.5](design/daymark-interface-refresh.md)的16维「来源→目标解释→Daymark规则→反例」及六条完整操作链，覆盖心智模型、信息架构、注意力、直接操作、连续录入、密度/排版、空间/运动、颜色/材质、时间、层级/批量、恢复、辅助、本地化、四形态、账号信任与性能。原「方向通过」不再视为整体设计通过，日历/完整时间/层级级联/真实账号与失败态仍需专项闭合。

原型修正标题整行误开详情和装饰信息图标：标题直接编辑、空白选择、信息独立，Ctrl/Shift/方向键、多选时方框选择和单项详情禁用；Esc 提交合法标题、明确取消、空标题阻止切范围。详情表单固定上沿，导航/详情有限宽；标签与子任务分工、独立提醒入口、无日期不强制时刻；320px 工具区单行。仅更新设计稿/契约，未改 Qt/Go 产品源码。

最终 Chromium 合成原型 **31项通过**，含实际鼠标事件、原行/详情共享标题、合法退出/非法阻止、稳定选择、批量完成/撤销、日期空值/独立提醒、子项、宽窄草稿与焦点、连续标题录入、320px 三场景和 1440px 宽度上限。鼠标复验曾失败：失焦收起行导致下方目标在按下/松开间移位；修为提交与布局收敛分离、手势结束后再收起，首次点击通过；另一次中断是测试工具重复声明变量。追加长分类名曾触发网格默认最小宽度溢出，改为可收缩轨道、标题单行省略并提供完整名称提示后最终全轮通过。样例对比度计算：正文约15.5、卡片辅助字5.0/5.41、焦点对选中底5.13/5.19、控件轮廓3.33/4.36。实际读屏、IME、物理 DPI/窗口合成未验证；静态截图未加载宿主 Lucide，不宣称图标实体渲染已验收。

既有源码的 Windows Release 构建通过，保留 SDK 许可服务锁警告及既有编译警告，不称零警告。原生 `task_service` 基线 1/1 PASS（1.19s）；首次缺 DLL 搜索路径失败，补齐 kit 后沙箱内仍无输出失败，沙箱外同一合成用例通过。新构建的 `task_list_interaction` 基线 1/1 PASS（33.36s）。构建及这两项测试仅是未改产品源码的基线，不表示新界面已经进入 Qt。217份文档本地链接与 diff 空白校验通过。最终原型 SHA-256 `d191ef5392c0d3f5d01f576dcfb67f9c1658c7ded89af760a79ca59a983686a9`。

用户选定宽窗右侧详情栏、窄窗覆盖式详情。按[设计与验收契约](design/daymark-interface-refresh.md)分四批：设计系统与主窗、桌面三形态、账号中心、账号恢复。使用现有发布基线做对照。设计稿使用合成资料；Qt 客户端和账号服务的实现及验收另行记录。

用户反馈首稿偏离 macOS 提醒事项，另开设计 agent 重做原型，同时逐区提取窗口材质、导航与搜索、卡片、正文工具、任务行、行内编辑、详情和响应式状态。独立 Chromium 实测 1008 px 窗口的侧栏约 267、正文 464，详情面板约 269 加外缘间距；标题/正文 36/14、卡片圆底/内图标 24/14、完成圈 16。新版已验证搜索清除、分类与任务新增、行内编辑、筛选与关注同步、详情箭头、宽窄切换保留草稿、关闭恢复焦点、组件共享范围、账号分区、浅深色及 320 px 无横向溢出。此次为设计稿，Qt 原生及真实服务留到实现切片验收。

精修自审已闭合七项问题，见设计稿 §11：普通选中保持行高、快编主动展开、常用宽度工具区固定、长详情标题换行、窄屏导航折叠、完成/移出范围焦点回退、标签与关注独立以及日期字段。浏览器实测 48 px 工具栏、来源箭头误差 1 px，草稿/筛选/焦点、日期无时间、浅深色及 320 px 回归通过。仅更新原型和契约，产品 Qt 构建与实网不作为本轮证据。

追加按产品哲学复审，形成九条行为约束：标题即可开始、默认按需开详情、范围和视图分工、完整时间语义、账号可选、主窗与桌面范围各自保留、三桌面形态的职责、完成可撤销、品牌服从内容。原型据此调整默认状态、快速记录及反馈，日历四尺度和完整属性仍进入专项设计验收。

哲学复审原型验证通过：初始收起详情、无日期/分类/提醒的标题录入、完成与跨范围撤销、搜索/筛选空态清除、窄屏持续录入，及原有列表/焦点/宽窄/浅深回归。窄屏新增验收曾失败，实际标题 y=299 px；诊断为两行 grid 自动分配剩余高度，显式导航自然行高/正文剩余空间后 y=245 px，320 px 无横向溢出。记录的是合成浏览器交互；正式任务事务、撤销和账号能力仍由 Qt/Go 实现验收。

## CHROME-03 / UX-79 Windows 窗口边框与客户区（2.2.4 已发布）

源码 `fdead442f4bb927c054b6cfbf9f55dc829a999b6`，注释标签 `v2.2.4` 对象 `835e59a7c22b05266c4a488ffc07d8e28fa81448`。四类日常流程见[工程方法](engineering.md)，发行入口与恢复见[发布规则](release-policy.md)。

- `main` 的[源码门禁](https://github.com/downdone/daymark/actions/runs/42577058458)通过并跳过同 SHA 的桌面重跑。[标签候选](https://github.com/downdone/daymark/actions/runs/42577058452)是唯一正式 Windows 构建，CTest **52/52**（486.89 秒）、QML lint、CRT/包结构通过，生成托管候选和安装验收 host。[同步 CI](https://github.com/downdone/daymark/actions/runs/42577058673)独立通过。本地 2.2.4 复验 2/2，发布相关 Python 守卫 37/37。
- [受保护发布](https://github.com/downdone/daymark/actions/runs/42579379317)一次执行签名、独立部署、上传和并行公开验收，工具版本 `576a336`。匿名安装 3/3，覆盖启动、运行中拒绝、修复和卸载保留资料。匿名公网 2.2.3→2.2.4 实际准备、退出重启、持久提交、删除旧程序及 SQLite 保留均通过，19.982 秒（其中 Qt 更新 12.718 秒）。报告的源码和资产身份与 GitHub API 核对一致。
- GitHub Release `438823862` 含 7 项资产。[完整安装包](https://github.com/downdone/daymark/releases/download/v2.2.4/Daymark-2.2.4-windows-x64-setup.exe) `726618983`，SHA-256 `e139ff5937431eefb3a3aafa0fe0eafc9ecc8e34eb07d11be5641deade73c9d8`。[便携包](https://github.com/downdone/daymark/releases/download/v2.2.4/Daymark-2.2.4-windows-x64.zip) `726618982`，SHA-256 `a6cad4a8f7aad4832d0584eb541cb2f24ba694a4ee78ec34cb8a3eb4ead9adec`。沿项目固定指纹自签名策略，非 Windows 公共发行者信任。

2.2.3 用户报告普通窗口右侧和底部黑带，设置叠在主窗前时两窗各有黑带，浅色背景上边界难以辨识。按 P-13 与 UX-79，保留融合顶区与 Windows 窗口层次，恢复系统可辨识的细边框，保证高 DPI 下正文完整覆盖客户区、四边可缩放、最大化避让任务栏。先对照 Win32 客户区与 Qt 渲染尺寸，再覆盖普通、缩放、最大化还原和模式切换。涉及共享 Windows 适配与原生验证，不涉及同步、协议、偏好格式或数据库。

- 150% 实机旧版回归复现 Win32 客户区 1372×1031 px、Qt 1350×975 px，分别多出 22 px 和 56 px。按[窗口契约](design/windows-title-bar.md)移除原生 caption 并保留系统缩放窗框，共用非客户区计算；最大化限制原生外框以避开任务栏。普通合成窗实拍可见细边框与圆角，叠放窗分别通过 DWM 外框与客户区断言。最大化客户区与工作区同为 2560×1528 px，最大化中切换装饰保留原生 placement，观察到 1 px 装饰差异，回归容差仅 1 px。
- 修复阶段 Qt 6.10.2 Release 构建通过。`window_chrome` 1/1 PASS（1.89s，Qt Test 6/6），覆盖实际边/角消息、叠放、尺寸调整、八轮模式切换、最大化按钮和标题区双击、还原与隐藏。相同 Win11 显示器上将 Qt 有效 DPR 提高至 2.0，原生案例复验通过（Qt Test 3/3）。`title_bar_ui`、`title_bar_layout`、`qml_startup`、`account_access` 4/4 PASS（76.24s，退出受限沙箱后以合成资料执行）。物理混合 DPI 多屏与其他平台仍未验证。

## CHROME-02 / UX-80 顶区稳定与更新通知（2.2.3发行完成）

发行冻结源码`25a7f24a2ee2fe75965c60927c145b76165db091`：main MSVC42541171175 **52/52 PASS（470.40s）**及同步42541171311成功后才推注释标签v2.2.3（对象`733ffdf3abefb9b85392ee674bb9208d6b200046`）。正式候选42543020867 **52/52 PASS（484.22s）**、lint/包结构通过；签名/独立部署/发布42545413374成功，公开安装42545873062通过。

公网升级首轮42545868088在完成新Qt提交/清理后，观察器再次读取current.json遇到临时PermissionError；Engine按契约先写cleaned journal、再原子清除current.previous，脚本原先只在轮询内读取journal，随后直接读取current形成竞态。修复仅在测试工具中将两个一致记录一起放入原90s轮询，保留全部状态、版本、资料和程序错误断言；新增4个反例/边界，发布工具单测14/14通过。生产EXE、包、tag不修改，不增加超时；工具提交使用[skip ci]，随后重新验证同一公开2.2.2→2.2.3链路，不重复编译无变化的产品或覆盖资产。

### 2.2.3正式交付证据

- 生产源码及不可变标签见上文。[main42541171175](https://github.com/downdone/daymark/actions/runs/42541171175)与[正式候选42543020867](https://github.com/downdone/daymark/actions/runs/42543020867)各自完整52/52通过及lint/包结构通过；本地2.2.3版本构建及两项标题栏复验2/2、26.79s。完整发行身份见[证据](evidence/windows-release-2.2.3.json)，本地MinGW不混入正式MSVC资产。
- [签名、独立部署及发布42545413374](https://github.com/downdone/daymark/actions/runs/42545413374)成功，五程序固定指纹自签名、实际Qt/CRT来源和窗口启动、Setup/卸载器签名、包内安装验收及7项公开资产digest核对，ready JSON/签名最后上传。沿项目固定证书策略，尚非Windows公共发行者信任，无根证书导入。
- [匿名公开安装42545873062](https://github.com/downdone/daymark/actions/runs/42545873062)通过：Unicode/空格目录、注册、Qt RUNNING/模块来源、运行中拒绝、两次修复、旧程序清理和卸载保留资料；持久Qt日志**3 passed / 0 failed / 0 skipped，48.878s**。[证据](evidence/windows-installer-2.2.3.json)的日志SHA256、Setup SHA256与公开asset digest已逐项核对。
- [最终匿名公网升级42546731691](https://github.com/downdone/daymark/actions/runs/42546731691)通过：公开2.2.2→2.2.3、自动prepare、真实Qt保存退出/重启、持久COMMIT/RUNNING、旧exe删除，合成SQLite及未知/修改文件保留；前后各29个模块来自对应payload，无fixture或信任覆盖，30.703s（其中Qt更新22.483s）。[原始结构化证据](evidence/windows-update-2.2.2-to-2.2.3.json)由成功job直接提取，并绑定生产源码25a7f24和只读观察工具78b09b5；保留首轮失败，不移动标签或覆盖已签名资源。
- [便携包](https://github.com/downdone/daymark/releases/download/v2.2.3/Daymark-2.2.3-windows-x64.zip)：44,520,119字节，assetId725806851，SHA256 `aaea48caca621d8450f5b4abbc942f61e2ba79dd93816a4bfc832b2bb239b79c`。[完整安装包](https://github.com/downdone/daymark/releases/download/v2.2.3/Daymark-2.2.3-windows-x64-setup.exe)：43,623,712字节，assetId725806853，SHA256 `df701c1a89ac91294ded6a34c7a7680cf1fd30db7b17973505c076d2ceb76c00`。精确7项资产与边界见发行证据。
- README、状态、版本索引、设计及交付指南已同步；最后仅文档/证据提交按链接、元数据/隐私与diff校验，以[skip ci]避免再次完整编译相同产品代码。正式程序身份始终绑定v2.2.3源码25a7f24，观察工具及收尾提交不替换该身份。

用户反馈2.2.2切换收集箱/今天时整窗布局上下跳动、更新就绪提示与白色正文难以区分。本轮先复审主窗/设置/账号的顶区、正文和弹层预算，再修复与验证，不改已发布标签。根因是主窗header高度依赖可选副标题，设置header也依赖当前分类说明换行；更新Pane未定义通知表面。

方案沿HIG内容优先、一致性、清晰反馈与适应性（P-13/15/17/18，UX-79/80），见[设计与融合关系复审](design/title-bar-layout-stability.md)：主窗固定单行标题度量；辅助日期/搜索统计宽窗同行、窄窗/大字移入原页脚，不为空副标题占行。主窗字标、页标题、工具及窗口控制共用一级中心轴，按钮保持顶边热区；设置按分类标题首行、账号按品牌组合中心对齐，不强行统一三种窗口高度。设置按全部说明的最大自然高度稳定正文起点。通知采用正文右下惰性卡片，避开导航、快速输入和底部动作，实体蓝色表面、边界、图标、标题、版本分行及主次按钮；不抢焦点，稍后返回最近有效位置，原保存重启链不改。

先补坐标回归确认旧代码FAIL：收集箱→今天header **60→78 DIP**，11.63s用例明确失败。用户追加融合复审后完成整窗轴线、40次主窗页面、16次设置分类、账号同轴/登录注册和通知宽窄/浅深/200%/高对比截图。Release构建、QML lint（零警告）及214份文档链接校验通过。

完整52项CTest **51通过/1失败（481.32s）**，唯一失败是通知Enter重启意图未完成。补齐Enter/Return与非重复按键处理，并把重启派发移到主窗的稳定上下文，避免关闭惰性通知使处理上下文失效。三项复验中标题栏7.59s、启动39.51s通过，通知测试在键盘按下关闭按钮后出现辅助代码失效引用；修正pressKey为持有窗口QPointer，松键时不再读取销毁/脱离场景的按钮。最终两项 **title_bar_ui/title_bar_layout 2/2 PASS（25.03s）**，明确完成标记、40+16切换、不抢焦点、返回最近焦点、忙碌禁重启、释放和单次重启意图全部验证。保留失败及修复链，不把增量结果写成最终快照重新跑52/52；未重复无关用例。

最终CTest生成5张合成原生客户区截图，已复看主窗共轴、设置稳定说明预算和正文右下通知；[证据](evidence/title-bar-layout-stability.json)记录精确源码文件哈希、各轮PASS/FAIL与截图SHA256。此前直接GUI调用的默认Shell退出值不足以证明完整动作，本轮最终验收采用CTest真实进程退出、明确完成标记和截图，不以空日志判定成功。

新增独立title_bar_layout（45s保护/50sCTest），原title_bar_ui的30s/35s不改；先前合并探针验收接近原预算，现按覆盖范围拆开，不延长旧用例或删断言。所有输入为QTemporaryDir合成资料；通知UI夹具版本9.9.9不代表实际安装更新。以上本地证据的后续正式交付已完成，精确结果见本节发行记录。2.2.2标签/资产不修改；物理读屏、多屏/DPI及macOS仍UNVERIFIED。

## CHROME-01 / UX-79 Windows融合顶区与2.2.2发行（完成）

用户要求新增Daymark融合顶区并可切换系统原生，完成后发布新版本。功能覆盖主窗/设置/账号，按设备持久化，保留窗口外框、状态、焦点、草稿、关闭保护和更新写门；Win32非客户区适配隔离在platform。设计与单代理自审见[十二项契约](design/windows-title-bar.md)。2.2.2安装包、便携包和签名更新资源均已公开，实际安装与2.1.1→2.2.2公网更新通过。

2.2.0本地/main通过，标签候选48/50失败；2.2.1本地与标签候选51/51通过，但main新增生命周期用例50/51失败，已知ScrollPhysics目标销毁竞态，因此两版均无程序资产，空Release转草稿、原标签保留。2.2.2保留原有CalendarMetrics与周行值快照，卸载前显式detach滚动策略并清空目标、取消列表创建；全量探针只强制完成真实可见场景的控件，独立16种月/周/日/年×字号×立即/绘制后关闭用例保持零QML警告与旧页弱引用门禁。共享单例尺寸实验造成回归，已撤回未提交。

2.2.2 Release构建与QML lint通过（无lint警告），calendar_lifecycle/qml_startup/desktop_surfaces **3/3 PASS（100.33s）**，最终本地完整CTest **51/51 PASS（460.23s）**。冻结源码`13e68f064bda6e66df1bd2575fd8468b0e2367f1`已推送main，账号同步42473347105成功，MSVC完整构建42473347093 **51/51 PASS（477.13s）**及lint通过后，才创建并推送不可变注释标签`v2.2.2`（对象`c9ee81a7c520b6eb3c02ebda155fb54360c45a6e`）。源码Release42475170554成功，正式标签候选42475170289 **51/51 PASS（474.76s）**，lint、包结构及归档通过。本地完整套件退出时出现一次既有ToolTip销毁期height-null警告，不将完整进程宣称为零警告；独立日历16种生命周期用例的零警告门禁已通过。

### 2.2.2正式交付证据

- [签名与独立部署/发布42477036184](https://github.com/downdone/daymark/actions/runs/42477036184)成功：五程序固定指纹自签名、独立Windows实际Qt/CRT来源与启动、签名Setup/嵌入式卸载器、安装验收及7项资产digest核对，ready JSON/签名最后上传。证书沿项目固定策略，不导入根证书、不冒充Windows公共发行者信任。
- [实际匿名公网升级42477474916](https://github.com/downdone/daymark/actions/runs/42477474916)成功：公开2.1.1→2.2.2、自动prepare、生产Qt保存退出/重启、持久COMMIT/RUNNING、旧exe删除，未知/修改文件与合成SQLite保留；无fixture或信任覆盖。45.825s，其中Qt更新24.797s，前后各29个模块来自对应payload。[原始结构化证据](evidence/windows-update-2.1.1-to-2.2.2.json)直接提取成功job输出，身份与公开资产核对一致。
- [公开安装验收42477479819](https://github.com/downdone/daymark/actions/runs/42477479819)成功：匿名下载同一Setup、固定指纹及版本验证，QTemporaryDir真实Unicode/空格路径安装、注册、Qt RUNNING/模块审计、运行中拒绝、两次修复、旧程序清理和卸载保留资料；持久Qt日志**3 passed / 0 failed / 0 skipped，51.404s**。[安装证据](evidence/windows-installer-2.2.2.json)的日志SHA256和Setup哈希已与实际文件/公开digest核对。
- [便携包](https://github.com/downdone/daymark/releases/download/v2.2.2/Daymark-2.2.2-windows-x64.zip)：44,495,824字节，assetId723778672，SHA256 `754bc72bcde4bf7b514a64e023fc01a1a283053e619e85d783d22ee40aad3320`。[完整安装包](https://github.com/downdone/daymark/releases/download/v2.2.2/Daymark-2.2.2-windows-x64-setup.exe)：43,598,832字节，assetId723778677，SHA256 `fd671b5fd9b7a36d09e34526fb0a189e5f5e3b0d0dbf0506be9b9cf279c16d05`。完整身份、各门禁与其余5项资产见[本轮证据](evidence/windows-title-bar-2.2.2.json)。正式包由MSVC候选生成，本地MinGW构建不混入公开资产。
- 已更新使用说明、README、交付指南、当前状态和版本索引，清除旧“三平台CI/无安装器/未发布”描述。发行后的收尾提交只含文档与证据，执行文档链接、元数据/隐私和diff校验，使用`[skip ci]`避免再次完整编译同一功能源码；发行门禁始终绑定上述精确标签源码。

客户区截图只证明QML绘制，不把遮挡或黑屏当原生视觉PASS。物理多屏/DPI/读屏、Snap悬停及非Windows仍UNVERIFIED。

## MEM-04 优化实现与2.1.1发行（完成）

用户已授权完成自审、实现、测试、推送及新版本发布。单代理使用autonomous-project-loop；不改写已发布标签，不混用本地MinGW与正式MSVC产物。该轮正式Windows程序为2.1.1；生产源码为`76a74df801d334fa7c5db3cdaa87d9d81b438f5f`，标签`v2.1.1`已推送。

| 切片 | 实施与验收 |
|---|---|
| OBJ-01 选择器 | 日期/时间fallback在打开时创建、关闭动画结束后释放；inline不建fallback。隔离生命周期测试覆盖取消、选择、重开、键盘及200% |
| OBJ-02 共享菜单 | 主列表只持有一份菜单，打开时捕获taskId/version；不随当前选中项漂移，模型使目标失效时关闭 |
| OBJ-03 窗口与页面 | 设置仅创建当前可见分类，保留导航/滚动；独立日历保留轻根和窗口状态，关闭后卸载内容；隐藏工具窗释放可重建场景图。可见小窗保持持久画布，层级临时hide不触发回收 |
| OBJ-04 临时计划 | 取消导入立即失效UI代次、排队discard，切资料时清除旧计划；晚回调不恢复旧预览。真实临时SQLite覆盖取消零写、旧计划拒绝及重新预览成功 |
| OBJ-05 图形 | CurveRenderer因真实图标回归拒绝发布。保留Geometry/MSAA，只在颜色/路径变化时重建Shape；原生恢复图标像素检查与浅深两组6转换通过 |
| OBJ-06 回归与发行 | 本地Qt6.10.2 Release构建及QML lint无警告，完整CTest **48/48 PASS，453.41s**。GitHub main源码/桌面与Account/sync通过；正式MSVC候选完整48/48 PASS（446.89s）、QML lint/打包及五程序自签名通过。独立部署/安装发布、公网2.0.2→2.1.1及带持久日志的公开安装验收均PASS |

同机D3D11/DPR1.5、20条合成任务的原生34阶段，双窗启动可达对象**30,029→17,157**，私有提交**297.84→254.62MiB**、私有工作集**242.25→202.00MiB**；十次设置重开后提交**495.83→312.95MiB**，全部隐藏**500.52→204.01MiB**。完整对照见[对象审计](design/object-management-audit.md)和[脱敏证据](evidence/object-management-after.json)。这是本地最终Geometry实现的单轮阶段快照，不是正式MSVC资产测量、统计SLA、逐字节堆/GPU归因或跨机器内存保证。此前220/190MiB预算已撤回，2h/物理多屏/读屏及非Windows仍UNVERIFIED。

自审覆盖拥有者/销毁时机、草稿与焦点、菜单目标身份、异步代次、资料隔离和窗口呈现；不是独立评审。不使用定时trim/全GC，不改变schema10、HTTP JSON v1、Qt6.10.2及现有更新提交/清理语义。

发行过程失败如实保留：2.1.0在GitHub生成码门禁发现16个已登记setup错误码未同步Qt映射，未上传程序/ready资产；已取消过期构建，将空Release转草稿，原`v2.1.0`保留不移动。2.1.1补齐映射并增加两个生成契约CTest，桌面/标签编译均先通过源码门禁。正式发行与公网证据见本页发行表及下列记录，不以本地48项代替。

### 2.1.1正式交付证据

- 精确生产源码`76a74df801d334fa7c5db3cdaa87d9d81b438f5f`，不可变`v2.1.1`；[正式候选42389695899](https://github.com/downdone/daymark/actions/runs/42389695899)完整48/48、446.89s。main源码/桌面42389564764及同步42389564848均成功。
- [签名/独立部署/安装发布42392523180](https://github.com/downdone/daymark/actions/runs/42392523180)：五程序固定证书指纹验签、独立Windows实际原生窗口/Qt与CRT来源、签名Setup及嵌入式卸载器；7项公开资产逐个GitHub digest核对，ready JSON/签名最后上传。
- [匿名公网升级42393012685](https://github.com/downdone/daymark/actions/runs/42393012685)：2.0.2→2.1.1、自动prepare、生产Qt保存退出/重启、持久COMMIT/RUNNING、旧exe删除、未知/修改文件及合成SQLite保留；无fixture/信任/API覆盖、无账号/资料上传。完整32.632s，其中Qt更新22.825s；前后各29个模块来自自己的payload。[结构化证据](evidence/windows-update-2.0.2-to-2.1.1.json)由成功job直接输出提取，未依赖86MB程序归档下载。
- [公开安装最终验收42394028927](https://github.com/downdone/daymark/actions/runs/42394028927)：匿名下载同一Setup、固定证书/版本验证，QTemporaryDir真实Unicode/空格路径安装、注册、Qt RUNNING与模块来源、运行中拒绝、两次修复、旧程序清理、卸载保留资料。Qt自身持久文件日志1007字符，实际完成标记及**3 passed / 0 failed / 0 skipped，44.992s**均验证；[证据](evidence/windows-installer-2.1.1.json)绑定安装包与日志SHA256。首次空stdout门禁不足已如实记录并修正，最终不再凭空日志判断通过。
- [正式便携包](https://github.com/downdone/daymark/releases/download/v2.1.1/Daymark-2.1.1-windows-x64.zip)：44,442,698字节，assetId721283811，SHA256 `b6c98a00b18414612037aee187502dd462464769865c5817e92518d2bccff98e`。[安装包](https://github.com/downdone/daymark/releases/download/v2.1.1/Daymark-2.1.1-windows-x64-setup.exe)：43,549,648字节，assetId721283816，SHA256 `ad200a8024067a3d46deb60af70cc5cbaa3ef8e3ac52aa2bbc53de3e7dea1a0a`。
- 本机两项CDN下载180秒有界超时，分别只收到7,355,715/130,365字节，已标为.part且不分发；没有把它们当成功本地包，未反复重试。正式公开包及独立匿名下载/安装/更新均成功。本地内存测量、正式MSVC和其他机器现场仍分别归因。

## MEM-03 对象管理全面审计（分析与诊断实现完成）

用户要求重新审视200MB级占用，已暂停MEM-02初稿预算，不作为合格线。完整[对象审计](design/object-management-audit.md)覆盖QML/窗口/选择器/编辑/菜单/图标/数据模型/线程/同步/导入预览/更新/日志持有链、销毁时机和风险；[脱敏证据](evidence/object-management-audit.json)含实际快照，不能把可达QObject清点等同全堆字节归因。

新增显式`--object-audit-report <新路径>`隔离诊断：QTemporaryDir、TaskService预建20条任务、34检查点，已有报告拒绝覆盖，禁用用户data-dir；正常启动不采样。新参数已接入日志隔离。原生D3D11/DPR1.5：启动可达QObject30,029/QuickItem13,455，当前可见链候选647；未打开独立日历仍有6,581对象，设置1,413、账号343。39个CalendarPicker（3159子树对象）、32个DateField、3套TaskTimingFields，主任务行11个/单行最多495对象，小窗行5个/单行78。子树统计重叠，不能相加；1169离屏源对象不代表1169已分配纹理。Task固定结构1296字节，少量任务的约四套固定结构约101KiB，不含字符串/JS堆。

同Qt的空QQuickWindow独立短测：单窗58.32MiB私有提交，双窗89.20MiB（无QML/Controls/字体/业务，不是同功能对照）。完整客户端初始297.84MiB，首次设置/账号/独立日历后依次约367/434/496MiB，隐藏后不明显回落且sceneGraph仍初始化；十次设置重开对象数稳定。最后仅球/全部隐藏仍29595对象、500.52MiB；单次诊断GC不显著下降。结论是过度创建＋首次使用后图形资源长驻，未证明持续泄漏或逐字节驱动归因，不宣称优化完成。

已实现/构建诊断和真实集成测试：初轮object_lifecycle_audit、widget_pointer_ui、performance **3/3 PASS，77.34s**。日志隔离修正后的最终诊断定向复验 **1/1 PASS，70.59s**；真实Windows完整34阶段PASS，日志/资料均临时；runtime_diagnostics另1/1 PASS（0.83s），QML lint、证据结构/隐私及diff检查PASS。原型热插入/混合DPI及私有ItemLayer枚举不足的记录保留在build，不替代最终证据。堆分配栈、GPU字节、2h/物理多屏等仍UNVERIFIED。暂未改生产UI/业务/schema/协议，不自动推送/发布。

下一优先级OBJ-01闲置日期/编辑内容按需创建，OBJ-02主列表共享菜单，OBJ-03低频窗口生命周期；同时定义临时ImportPlan的显式discard/profile代次。不要先重做SQL，也不通过trim/定时全GC伪装低内存。

## MEM-02 内存专项（设计与初步取证完成，优化未实施）

用户确认主窗口＋小窗/少量任务出现300多MB。已完成[专项设计](design/client-memory-specialist.md)，按十二项标准覆盖目标、选型、架构、生命周期/接口、协议/数据库、UX/可靠性、分层验证与单代理自审。先测量/归因，再图标离屏层对照、低频UI惰性创建、隐藏资源、投影/同步峰值，逐片实施；未改生产代码，不宣称已优化或已定位唯一根因。

同一个2.1.0本地Release平铺payload，QTemporaryDir合成20条今天任务，真实Windows、清SDK环境，各场景独立20秒，后10秒采样中位数：仅主窗私有提交244.71MiB/全工作集262.85MiB；主窗＋小窗私有提交297.05MiB/私有工作集241.52MiB/全工作集305.88MiB，采样提交峰值305.36MiB。可见顶层窗分别1/2。每场景仅1次、无DPR/实际图形API/GPU/长期测量，不是最终SLA或前后优化证据，不能把约52.34MiB开窗路径增量全部归GPU/图标。脱敏摘要及样本见[证据](evidence/memory-specialist-baseline.json)。

代码确认Glyph逐项layer＋4x采样，品牌8x；设置四类内容同时创建，主窗/独立日历及多个工具直接实例化。它们是优先候选，收益尚未测；日/周年Loader和连续月历复用已有，不重复认领。方案保留稳定画布、菜单层级、输入草稿/IME、提醒及同步，不采用工作集trim或定时全清缓存。拟定主场景提交≤220MiB/私有工作集≤190MiB等目标，正式成本阶梯/5次原生基线后冻结，不作跨机器硬保证。

临时诊断程序构建PASS，两场有效短测PASS；初次夹具列名不匹配已修正，失败不记样本。当前performance CTest 1/1 PASS（3.26s）；未重跑无关整套测试，前一任务44项不充作本专项实现验收。下一切片MEM-02-A正式可重复夹具/Qt最小成本阶梯，随后B共享图标渲染对照；本轮方案供用户评审，不自动推送/发布。

## WID-08 / SETUP-01（实现通过，实际安装包验收中）

按用户授权修复Mini小太阳及置顶拖动，单代理执行新增能力标准：[指针设计](design/widget-pointer-move.md)、[安装器契约](design/windows-installer.md)、[ADR-035](ADR/035-native-windows-installer.md)均完成自审，没有冒称独立评审。开发候选版本2.1.0，线上正式版本仍2.0.2；不自动推送、发布或打tag。

WID-08：Mini太阳统一执行主要动作，常驻Mini也可展开；Panel/Mini/Ball共用单一DragHandler→C++位移，不再在QML抓取中转交startSystemMove。位移不改窗口层级，锁定/穿透结束拖动，可再次解锁拖动。实际QML Mini点击与Mini/置顶Panel拖动、锁定恢复测试PASS；物理多显示器跨DPI、用户现场偶发问题仍UNVERIFIED。

SETUP-01：每用户原生NSIS向导，签名managed布局、根宿主/Qt完整离线部署、HKCU/快捷方式/卸载、安装SDK JSON/稳定错误码/Win32细节。可信索引验签及全文件散列、运行占用拒绝、外安装互斥、同卷暂存/回滚与崩溃恢复、损坏程序修复、反复重装备份链、RUNNING后清理、保留未知/修改文件。数据库schema10/HTTP协议不变，无新服务/系统服务/Root证书导入。正式CI门禁保持，本地候选不生成正式更新manifest，不把本机MinGW冒充MSVC线上升级。

构建PASS。全量CTest **44/44 PASS，428.72s**（本轮中间快照）；最终安装SDK调整后针对性 **7/7 PASS，44.63s**，实际Mini/置顶Panel QML拖动最终 **1/1 PASS，4.05s**。首次Mini探针因零时间戳的合成鼠标事件未触发DragHandler，修正测试事件时间戳后通过；安装事务首轮Windows内部句柄阻止目录改名已通过外锁重设计修复。一次旧SDK构建对应更新后“损坏程序修复”夹具失败，最终重建后7/7通过。实际签名Setup/向导/安装启动/重装/卸载验收待产物生成，不提前写PASS。独立干净Windows、物理多屏/读屏以及macOS/Linux继续UNVERIFIED。

## TIME-01 智能时间输入（本地完成，未发布）

用户授权设计评审后全面实现，并要求固化新增能力工程标准。已将[统一设计标准](design/new-capability-standard.md)和[模板](templates/capability-design.md)接入AGENTS、engineering、工程原则P-22；后续新增能力默认覆盖功能定义、选型、架构、模块、协议、接口/数据、数据库、UX、可靠性、测试及评审，不涉及项说明原因。[TIME-01契约](design/task-time-recognition.md)和[ADR-034](ADR/034-offline-task-time-recognition.md)记录了单代理技术自审、问题修订及准入；没有冒称独立评审。

已实现：离线C++解析、主/小窗共用建议与手选/忽略、日期/时刻/截止/相对提醒、UTC及时区校验、原子任务创建/提醒、偏好持久化。手工选择优先，原文保留；日期默认不提醒，明确时刻才提醒，不猜结束时长；歧义/过期保留草稿要求选择/忽略，不静默保存成无提醒任务。现有任务编辑/导入/服务端不解析标题。schema10及同步HTTP JSON v1不变，无云/新RPC/第三方依赖。本地设置→通用→快速添加可关闭识别或配置纯日期提醒。

验证记录：Qt6.10.2/MinGW13.1 Release全目标构建成功。首次完整CTest **41/42 PASS，407.83秒**；失败为原有update_windows_flow，签名升级子链输出已通过、首次CTest未输出细分Qt Test失败位置。随后两个窗口子用例单独通过；审查发现枚举窗口可能早于ShowWindow，补同一窗口可见条件等待（不重开、不增预算），并显式输出Qt Test文本。最终受影响 **4/4 PASS，46.79秒**（解析/完整任务服务/完整工作区/更新事务），最终QML链 **1/1 PASS，3.13秒**；补充不支持日期词的保守边界和真实键盘事件后，解析/任务服务/QML **3/3 PASS，5.30秒**，42项各有通过记录；没有把首轮失败删去或冒称最终重新跑过一遍全量。见[脱敏证据](evidence/task-time-recognition-windows.json)。

解析测试覆盖中文/ISO日期、周/跨年/闰日、不支持日期词不误用尾部时刻、时刻/半点、相对时间、截止、禁提醒、误判反例、非法/多时间/范围/过去、DST gap/fold和输入/耗时上限。真实QTemporaryDir SQLite验证原子回滚、到期认领/去重；工作区验证主小窗日期一致、分类保留、非法override拒绝及忽略优先、本地设置重载。QML真实组件链验证建议、忽略与成功后恢复、手工修改、Tab/Enter/Esc事件、QInputMethodEvent组合输入防提交、失败保留/成功重置、小窗及200%文字。额外自审修正提交期间时间过期的静默降级风险，并修正建议弹层被布局管理的四项lint提示；最终daymark_qmllint通过且无警告。

真实Windows原生TIME01探针PASS，浅色、深色200%、时间选择弹层、小窗四份截图已检查；小窗选明天时显示“按所选日期安排”，避免与默认今天提示冲突。证据位于忽略的build/time01-*文件，截图散列在脱敏报告中。Windows最小尺寸约束产生setGeometry提示，窗口继续正确显示，未将其当QML错误或物理DPI验收。物理输入法候选/读屏/多屏和macOS/Linux仍UNVERIFIED；未新增后台唤醒承诺。

本轮保持单代理、合成临时资料，无真实用户库/账号操作；已实现代码/文档，本地发行版本仍2.0.2，未自动推送/打tag/发包。本轮早期构建中的QML语法、偏好类型校验遗漏和探针main宏名称冲突均已修复，原始build日志保留；完整回归仅运行一次，后续只复验受影响项。

## UPD-07 首次启动误报占用（本地修复完成，未发布）

用户反馈他机首次解压启动出现原生`update.instance_busy`。已查到FileLock把CreateFile/LockFileEx全部失败统一误报占用，丢失Windows错误；首次初始化与正常启动门也没有短暂竞争等待。现场根因尚未确认，不能宣称已有实例或要求删数据。沿UF-04/05/12、CT-04/05、HIG清晰反馈/可恢复（UX-09/11/13）修正分类、原生弹窗与本地脱敏日志，启动门等待有单调时钟预算，保留apply互斥和写门。

已实现：共享锁分类/有界获取逻辑供Qt与原生入口复用；正常launch门最多10秒，只等待真实字节锁冲突；apply/runtime安全互斥不放宽。原生中文弹窗按权限/共享占用/启动竞争给恢复建议，显示实际Win32码，并写安装目录内脱敏日志；不再一律建议重装。

真实证据：同一只读launch文件夹具，修复前退出30/`update.instance_busy`，修复后退出31/`update.lock_access_denied`/Win32 5；文件权限测试均恢复。Qt6.10.2 Release应用/宿主链接成功。相关CTest **4/4 PASS，20.57秒**：真实错误弹窗/关闭/日志、全新签名目录未经CLI initialize的首次根启动、原生签名升级/持久提交/清理、Qt控制器与SDK/锁/密码学。原生MSVC19.52独立干净重建和2/2测试PASS（0.81秒），不冒充VS2022或他机验证。证据在忽略的`build/upd07-final-tests.log`、`build/upd07-msvc-clean.log`及只读对照结果。使用隔离合成资料，不动用户库；公开GitHub脚本已去除提前initialize，但本轮没有再次运行公网验收。

过程失败保留：首次新增冷启动夹具等待继承stdout的EOF而超时，改为等待launcher本身退出；原生对话框控件ID与预期不同，改为枚举标准对话框类/子控件文字并用WM_CLOSE关闭；首次本地MSVC增量对象仍引用旧签名，干净重建后通过。原始日志保留，未放宽生产超时或跳过断言。沙箱未能可靠观察桌面窗口，最终原生测试在真实桌面权限下通过。

**发布版仍为2.0.2，本轮修复未发布**。现场根因还需对方机器的具体Win32码/日志，不能把只读夹具结论套用到他机；物理DPI/读屏、本轮完整40项及公网冷启动未重验。若要分发修复须制作新版本完整引导包；首期更新不替换安装根的旧launcher，不能仅靠payload自动更新修复旧入口。

## 已完成范围

用户授权完整实现Windows功能、启用GitHub并验证实际更新，选择项目自签名，允许官方地址通过受保护CI Secret编译。当前功能收尾CLOSE-01、发行启用UPD-06均完成；Linux/macOS按用户指示跳过。未覆盖用户数据库、不上传真实任务/隐私日志、不移动旧tag/资产，保持单代理。

| 功能 | 当前结果 | 证据与边界 |
|---|---|---|
| 本地任务/分类/标签/日历/重复/提醒/备份 | IMPLEMENTED / WINDOWS-PASS | 当前正式Windows CTest 48/48包含仓库、事务、查询、时间、工作区和导入导出 |
| 主窗/小窗/Mini/球及分类快查 | IMPLEMENTED / WINDOWS-PASS | 分类默认全部未完成/可选今天；快速添加/排序/菜单/穿透恢复及统一呈现已实现，相关真实QML/原生回归已通过 |
| 账号/同步/完成面板筛选 | IMPLEMENTED / WINDOWS-PASS | 官方/自定义URL、8字符密码、本地优先、资料隔离、冲突及分类/标签交集；真实Qt→Go TLS同步CI成功 |
| 全局日志与诊断 | IMPLEMENTED / WINDOWS-PASS | 本地有界脱敏日志、请求ID、Sxxx-Cxxx、Qt/TLS底层证据、复制详情/日志入口；不上传 |
| Windows在线更新 | PUBLISHED / PUBLIC-GITHUB-PASS | 原生SDK/CLI/Win32薄UI、自动prepare、保存退出、受限启动/COMMIT/RUNNING/清理；真实2.0.2→2.1.1通过 |
| Windows完整安装器 | PUBLISHED / PUBLIC-INSTALLER-PASS | 原生向导、当前用户安装/修复/卸载，固定指纹与实际持久Qt测试日志，资料保留通过 |
| 已实施性能优化 | IMPLEMENTED | 已交付索引/快照/增量模型/提醒判断等，现行测试通过；整应用/GPU/长期SLA未宣称已验收 |

## UPD-06 完成队列

| 事项 | 状态 |
|---|---|
| G0 仓库/权限与不可变源码核对 | DONE：明确downdone账号，API确认admin；旧tag未改，源码身份分开记录 |
| G1 自有签名/受保护环境/独立部署 | DONE：P-256公钥内置；四程序自签名与固定指纹验证；独立Windows实际Qt/CRT来源验证；不导入Root/TrustedPublisher |
| G2 两版正式资源发布 | DONE：2.0.1与2.0.2各有ZIP、ZIP.sha256、SHA256SUMS、更新JSON及签名五项公开资源 |
| G3 真实GitHub升级 | DONE：独立Windows从匿名公开资源升级，生产Qt保存重启、持久提交/RUNNING、删旧程序与保留任务全部通过 |

## 发行身份与资源

| 版本 | 精确生产源码 | 构建/最终发布 |
|---|---|---|
| [2.1.1](https://github.com/downdone/daymark/releases/tag/v2.1.1) | `76a74df801d334fa7c5db3cdaa87d9d81b438f5f` | [候选42389695899](https://github.com/downdone/daymark/actions/runs/42389695899)；[签名/独立部署/安装发布42392523180](https://github.com/downdone/daymark/actions/runs/42392523180) |
| [2.0.1](https://github.com/downdone/daymark/releases/tag/v2.0.1) | `9e5ead18f7e4d2a990f0eccbe8096dec48dfd0e1` | 固定源码[重建42160035601](https://github.com/downdone/daymark/actions/runs/42160035601)；[签名/独立部署/发布42161946172](https://github.com/downdone/daymark/actions/runs/42161946172) |
| [2.0.2](https://github.com/downdone/daymark/releases/tag/v2.0.2) | `0bdaca92b5a1158df035c830dd926307464125d6` | [标签构建42161583632](https://github.com/downdone/daymark/actions/runs/42161583632)；[签名/独立部署/发布42164523268](https://github.com/downdone/daymark/actions/runs/42164523268) |

历史2.0.2[Windows x64便携包](https://github.com/downdone/daymark/releases/download/v2.0.2/Daymark-2.0.2-windows-x64.zip)：44,041,439字节，assetId `715946759`，SHA256 `0b94cb2245b4070e164336570e05300aa269f5b45b866959100f9388aa06798b`。解压完整目录，运行根目录daymark.exe；versions内的payload不单独移动。无更新器的旧平铺包需先手动安装一次引导布局。

首次tag候选的打包失败未上传资产；恢复使用同一2.0.1源码、独立记录的已审查main工具SHA和run身份，重新完整测试，没有移动tag或把工具SHA冒充源码。2.0.1内部README保留原候选文案的问题已在2.0.2最终说明中更正，旧包没有覆盖。

## 真实验证

- **2.0.2完整Windows CTest 40/40，0失败/0跳过，389.75秒**；[桌面CI](https://github.com/downdone/daymark/actions/runs/42161582762)和[服务/真实Qt同步CI](https://github.com/downdone/daymark/actions/runs/42161582820)成功。本地2.0.2 Release链接完成，显式隔离版本探针退出0；更新组件4/4与公共验收包装器的原本地夹具回归通过。
- **实际公开GitHub 2.0.1→2.0.2 PASS**：[Windows验收42164528281](https://github.com/downdone/daymark/actions/runs/42164528281)、[脱敏结构化报告](evidence/windows-update-2.0.1-to-2.0.2.json)。源控证书pin、生产CLI内置公钥、匿名API/真实ZIP/真实Qt均使用正式资源；无fixture/API/信任覆盖。全部SQLite位于QTemporaryDir，未登录账号或上传任务。
- 实际Qt升级阶段**22.44秒**；完整验收94.439秒（包含60.631秒等待新版资源公开、1.23秒引导包下载及验证）。旧/新各29个Qt/SQL/CRT模块均观察到来自对应签名payload，子进程清除SDK/Qt搜索路径和CI凭据；新进程COMMIT/RUNNING与清理完成，旧exe删除，未知/修改文件保留，合成任务/SQLite完整性保留。
- 自签名验证：四个实际PE签名通过固定SHA256证书pin与独立CustomRootTrust校验；错pin、未签名、改PE、改清单/载荷、错key和错签名域均拒绝。改PE得到`TRUST_E_BAD_DIGEST 0x80096010`；系统/用户Root库不变。`signed`旧公共签名字段仍false，`authenticode.policy=self-signed-pinned/publicTrust=false`明确，不伪造Windows公共信任。
- 工程修复：MSVC显式标准头、独立UTF8、原生manifest去重；CRT十成员（含vcruntime140_threads.dll）逐个微软签名/版本/x64/散列校验；官方URL输入保留至所有CMake构建/测试/打包结束再清理，实际EXE必须包含配置；签名/部署报告与源SHA、工具SHA、触发run、全部文件散列绑定。原始失败均保留于历史与忽略的build证据。
- 收尾验证：发布元数据/隐私守卫15项通过，覆盖强制跟踪本地配置/密钥及大小写变体；198份Markdown相对链接和12项固定依赖来源散列通过。历史文件保留原字节前缀，再追加本轮原始过程。

## 密钥与GitHub配置

受保护Environment `windows-update-release`限制main/v*；更新私钥、代码PFX/密码、官方URL均为加密Secrets，公钥配置与托管开关已启用。源码仅含公钥、证书指纹与URL示例。自有私钥从临时build目录移入忽略的`config/signing.local`，owner/SYSTEM-only ACL和CurrentUser DPAPI验证通过，密钥身份未变，无明文私钥遗留；签名证书仅CurrentUser/My，不在信任根库。DPAPI绑定用户/机器，不能把普通文件复制当跨机恢复。

清单/索引签名认证更新来源；项目自签名EXE**不是Windows公共发布者证书**，仍可能有SmartScreen/未知发布者提示。见[自签名契约](design/update/self-signing.md)、[受控重建与GitHub配置](design/update/github-prerequisites.md)。

## 明确保留的外部边界

| 项目 | 真实状态 |
|---|---|
| 本机GitHub CDN | 首次匿名下载发生90秒读超时，未启动Qt。一次64KB有界范围读取HTTP206/7.207秒；未改TLS/代理、未盲目重跑。本次公网全链PASS来自独立Windows，不能冒充本机CDN恢复 |
| 另一台机器注册超时 | 诊断功能已实现；现场根因未确认，仍需该机新版详情/日志 |
| 物理DPI/多屏/读屏/睡眠/8h及Windows10最低build | 本轮没有相应实机验收；托管windows-2022和当前Windows局部验证不能替代，不阻塞已获授权的Windows功能/CI范围发布 |
| Linux/macOS | 按用户指示跳过，不实施、不构建、不宣称通过 |

[CLOSE-01与UPD-06完整原始历史](PROGRESS-HISTORY.md) · [文档导航](README.md) · [更新实现](design/update/implementation.md) · [诊断契约](design/runtime-diagnostics.md)。本地开发入口仍为build/Launch-Daymark.cmd，依赖开发Kit；可转发发行包请使用上述正式完整ZIP，不复制build/bin单个EXE。


MEM-04最终评审补记（2026-11-07）：CurveRenderer实验被原生截图评审拒绝，发行保留Geometry/MSAA。新增恢复后设置/最近删除/日历入口的声明ink与实际像素断言；该断言先捕获Geometry旧色，随后Glyph仅在颜色/路径改变时重建Shape后真实Windows通过，两组6条转换无尺寸事件/QML警告，截图已检查。不是通过提高阈值或忽略失败放行。最终选定版本原生34阶段PASS，启动可达17,157对象（之前30,029），提交254.62MiB/私有工作集202.00MiB；十次设置后312.95MiB，全部隐藏204.01MiB。未采用实验低值冒充发行数据，尚无逐字节堆/GPU归因或跨机器内存保证；完整脱敏数据见object-management-after.json。最终选定代码完整CTest **46/46 PASS，434.46s**，QML lint无警告；6项类型化复验PASS（165.62s），最终原生恢复图标/动画像素PASS。单代理源码/所有权/隐私/CI门禁自审通过，49项明确文件已暂存且源码隐私检查PASS；进入提交/推送/tag及正式MSVC流水线验收。


2026-11-07 GitHub门禁：b79329b及不可变v2.1.0已推送；Source Release和Account/sync成功，但Build/source-policy的generate-diagnostics --check发现此前安装能力新增16个setup key后未同步src/sync/Diagnostics.h。主程序当时仍在编译，无程序资产/ready发布。已取消两个过期编译，将无程序资产的2.1.0 Release转可恢复草稿，保留原标签，不覆盖资产或移动标签。修复为重新生成唯一来源映射，并增加diagnostic_registry/generated_sync_contract两个CTest、desktop等待source-policy、tag编译前同样检查。正式版本顺延2.1.1；不是绕过门禁或把旧源码标为通过。2.1.1最终本地构建及QML lint PASS（无警告），完整CTest **48/48 PASS，453.41s**；完全按GitHub source-policy命令复现的27项Python保护测试、源码隐私/版本、两个生成契约检查全部PASS。准备推送修复，先核对GitHub快速源码门禁，再创建v2.1.1，不移动v2.1.0。新的正式MSVC/安装/公网更新仍待验证。

2026-11-08发布工具修复：正式MSVC候选42389695899与main桌面/同步均成功；首次受保护发布42391537466签名通过，独立部署发现audit-native-imports.py固定nargs=3，拒绝新增安装helper的第四个参数，发布跳过且未上传程序资产。改为逐个审计所有提供的host，至少一个参数，CLI回归验证旧三项/新四项、第四项外部DLL拒绝及空参数拒绝；3项Python审计测试和实际本地四PE审计PASS，发布保护10项PASS。仅修main工具，保持v2.1.1源SHA/候选/标签不变，重新执行完整签名与独立部署，不重编已通过的产品。

2026-11-08获取工具修复：42391984474五程序签名与独立真实Qt/CRT部署均PASS，发布阶段固定NSIS ZIP散列拒绝了下载响应，未上传资产。本机复现Invoke-WebRequest取得141862字节HTML而非ZIP；原2,363,925字节官方ZIP散列仍与ADR一致。修正为官方文件直链+Windows原生curl、HTTPS及有界超时，新增ZIP头检查，保留原双散列。

2026-11-08正式发行：42392523180签名/独立部署/安装发布PASS，7项资产已附加v2.1.1，所有GitHub digest复核通过。42393012685真实匿名2.0.2→2.1.1更新PASS。安装宿主退出成功但默认Qt Test stdout为空，补充显式`-o -,txt`并在未来发布前检查实际完成标记；新增只读公共安装验收工作流，从同一精确tag build取得宿主、匿名下载现有签名Setup，在QTemporaryDir重复验证并保存完整输出，不替换任何已发布资产。Python发布保护10项、Python/YAML/全部新PowerShell块语法PASS；公共安装日志证据待运行。

安装证据补充：首次公开补验42393583562返回成功，但Qt在Windows重定向stdout仍为空；PowerShell命令空结果的-notmatch未能拒绝该空输出，不能把该日志门禁视为通过。改由Qt Test自身写独立文本文件，ReadAllText强制真实文件/字符串，再验证实际NSIS完成标记及3 passed/0 failed/0 skipped；发布器同样核对该文件。缺artifact的本地故障探针退出1并可靠写出Qt日志，证明文件日志路径有效。补验仍只针对不可变安装包，不重跑已通过的公开升级或产品全套。

2026-11-08 MEM-04收尾：Windows2.1.1正式发行及最终非空安装文件日志复核完成，事实汇总于本页首部；后续工具修复均仅修改main发行/验收逻辑，不改原tag/程序散列。macOS/Linux跳过，物理/长期、另一机器注册现场与全堆/GPU归因边界保留。

CHROME-01过程：首轮构建发现quint32→QJsonValue重载歧义，显式qint64后编译通过。偏好/readonly与写失败回滚独立测试均PASS。原生测试25秒阻塞，通过持久Qt日志定位到WM_NCLBUTTONDOWN：Qt全局过滤不足以覆盖同步非客户区消息，改为每个HWND的SetWindowSubclass/DefSubclassProc，Surface销毁及QObject销毁均解除；不放宽超时。一次隐藏启动原生probe未exposed明确排除；一次在链接未结束时尝试启动被拒绝，未计运行成功。后续只在编译完成后执行。

CHROME-01原生切片：改为HWND subclass后window_chrome CTest PASS（1.30s），内部6 passed/0 failed/0 skipped；实际同步最大化消息、八轮切换物理外框和句柄、普通/最大化/隐藏状态及写门/部分失败/持久化回滚均通过。未把此前25秒阻塞或hidden启动未exposed计为成功。开始2.2.0构建及实际QML用户链；其他平台/离屏只走原生默认且不调用Win32接口。

CHROME-01用户追加融合设计：第一版原生UI启动发现AbstractButton.action为FINAL，已改captionAction；实际用户链随后通过入口/三窗切换/任务和账号草稿/浅深200%/账号键盘关闭，到第11阶段发现最大化切换在下一事件轮状态不保持，尚未通过。用户要求顶区与界面融为一体，v2设计复用现有字标/页面工具、设置分类头及账号品牌，不增加独立横条；补充交互命中排除与正文可用区域契约。继续保留并定位最大化用例，不发布未通过产物。

CHROME-01首轮完整回归：Qt6.10.2 Release构建/QML lint通过（无lint警告），50项中47通过、3失败，340.98s，未发布。失败为desktop_surfaces终态帧/空闲回球、task_list_interaction的旧正文/场景坐标混用，以及qml_watchdog_late在短备注焦点前置场景中提前失败。已补充实际帧读取、交互/计时器诊断，箭头断言改为场景坐标；新顶区减少正文高度后暴露短备注被上次滚动裁切，按完整短字段定位修复。字体环境已按标准Windows测试入口补齐，但不能将其当短备注根因或把3项失败计为通过；继续针对性验证。原生新增IsZoomed与最小化/还原矩形断言、Enter键用户链均已通过针对性测试，尚待最终完整回归。

CHROME-01最终构建预检：Qt6.10.2 Release再次构建与QML lint无警告；强制Windows QPA的window_chrome/title_bar_ui两项PASS（8.02s），包括真实HWND IsZoomed、物理外框、最小化/还原位置、隐藏不唤起、三窗切换/草稿、日历场景→正文箭头、Tab顺序与Enter/Space。空闲回球验收改为呈现帧与空闲阶段分别计时，保留各自1500/1900ms预算与生产帧确认；非盲重试，不改变生产自动返回时序。最终50项完整回归进行中，先推送已通过切片启动Windows CI，完整门禁成功前不创建发布标签。

CHROME-01最终本地门禁：完整CTest **50/50 PASS，451.61s**；QML lint无警告，强制Windows QPA的原生用户链/Tab/Enter/Space及最终浅色主窗/设置、深色200%窄账号和恢复截图均PASS（截图仅客户区）。[本地证据](evidence/windows-title-bar-2.2.0.json)记录范围、摘要和图像散列，正式MSVC资产另验。源码`21a945bf8ace6709ce3b53abdbb792712e441a29`已推送main；不可变注释标签v2.2.0对象`7dfc6ef36119d0088c2ea11bf48db3b9da1d25ba`已推送，源码发布42451106147成功，正式候选42451106148进行中。main源码门禁成功，同步42450609779成功，桌面42450609807仍在运行；尚无2.2.0程序资产，不宣称正式发行完成。

2.2.0候选最终FAIL：main Windows42450609807完整通过，但标签候选42451106148编译PASS后48/50，qml_startup出现卸载上下文的CalendarMonthStream/CalendarPicker/ScrollPhysics访问；desktop_surfaces回球断言时实际returnRemainingMs仍25，hover/press/menu/keyboard/moving/visual均false。未生成或上传程序资产。保留原v2.2.0对象和失败记录，修复进入2.2.1，不移动标签：卸载前显式停投影/布局/回收Timer及清空ListView模型取消incubators，探针只执行有效QQmlContext的deferred控件；新增12轮快速/绘制后卸载。空闲验收预算2600ms=1000空闲+1500呈现等待+100调度，不改变生产1000ms逻辑；不盲重跑旧候选。

2.2.1生命周期补充：新12轮用例首次复验捕获WeekRow在延迟销毁期间读取已先销毁的CalendarMetrics.headingSize；不能仅清空列表就宣称完成。改为值类型rowMetrics，卸载前冻结必要尺寸并断开已销毁QObject依赖，正常可见时仍绑定实时尺寸；未加常驻日历、未屏蔽警告。最终calendar_lifecycle与完整qml_startup两项PASS（44.60s），QML lint无警告；51项完整回归已开始，源代码冻结准备推送。

2.2.1最终本地完整CTest **51/51 PASS，455.67s**，QML lint无警告；[证据](evidence/windows-title-bar-2.2.1.json)。不可变v2.2.1已推送，对象`6c7071b93b10426666edc1f703ab4710411048e5`，生产源码`d2c75ea7fc38374506ab5cabd97acb4eb5349e1e`。开始正式MSVC候选，不将本地通过替代签名/安装/公网升级门禁。

2.2.1远端main42469313594在MSVC50/51失败：新增calendar_lifecycle捕获ScrollPhysics目标已销毁仍求contentHeight，未签名或发布。完整复审不再逐个字段补空值：滚动策略detach先禁用绑定并清空目标，卸载前遍历视图解除滚动策略；两套纯主题日历尺寸由引擎级CalendarMetricSet共享，寿命覆盖可卸载页面，字号/间距实时跟随Theme。生命周期扩至16种（月/周/日/年×100/200%×立即/绘制后关闭），保持所有QML警告与旧页弱引用门禁。修复进入2.2.2，先通过main远端再打标签，不重跑旧失败候选。

2.2.2本地复审：共享CalendarMetricSet实验引入CalendarMonthGrid绑定回归，未提交，已撤回；保留原有CalendarMetrics所有权和值快照，聚焦显式detach滚动绑定。全量探针也限定为当前可见且真正挂接window.contentItem的控件，纯C++容器子树仍遍历，16种独立生命周期场景保留，不屏蔽任何QML警告。

2.2.2收窄修复复验：原有尺寸所有权恢复，显式滚动detach与可见场景的deferred遍历均保留；16种生命周期、完整startup和桌面组件3项全部PASS（100.33s），无QML警告，最终51项进行中。接下来先推送main并通过实际MSVC门禁再打标签，避免仅以本地结果继续产生候选。
