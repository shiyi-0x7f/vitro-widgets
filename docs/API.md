# Vitro Widgets API 2

交互画布、进程包和输入协议见 [API 3](API3.md)。

## 1. 包结构

```text
my-widget/
├── manifest.json
├── face.json
└── assets/  （可选，存放 PNG）
```

两个文件必须是 UTF-8 JSON。包目录名不参与组件身份判断，`manifest.json` 的 `id` 才是稳定身份。文件名固定为 `manifest.json` 和 `face.json`，不能通过路径跳转引用其他文件。

## 2. manifest.json

```json
{
  "id": "my-widget",
  "version": "1.0.0",
  "manifestVersion": 1,
  "minWidgetApi": 2,
  "name": "我的组件",
  "description": "可选描述",
  "category": "time",
  "spans": [[1, 1], [2, 1], [1, 2]],
  "capabilities": ["clock.minute"],
  "options": [
    {"key": "show-time", "label": "显示时间", "default": true}
  ],
  "stackable": true,
  "face": "face.json"
}
```

### 字段表

| 字段 | 必填 | 类型与限制 | 说明 |
| --- | --- | --- | --- |
| `id` | 是 | 字符串，建议小写 kebab-case，必须包含连字符 | 稳定身份。不能使用内置组件 ID，发布后不要更改。 |
| `version` | 是 | 三段数字版本，每段最多 6 位，禁止无意义前导零 | 例如 `1.0.0`。同一 ID 不要复用版本号。 |
| `manifestVersion` | 是 | 数字 `1` | 当前包格式版本。 |
| `minWidgetApi` | 是 | 数字 `2` | 当前宿主 API。必须精确匹配当前公开 API。 |
| `name` | 是 | 1–128 个字符 | 设置中心和组件库显示名称。 |
| `description` | 否 | 最多 256 个字符 | 目录说明。 |
| `category` | 否 | 最多 48 个字符 | 目录分类元数据。当前分类集合由宿主决定，未知分类不会增加权限。 |
| `spans` | 是 | 至少一项，最多 48 项，每项为 `[cols, rows]` | 每个尺寸只能出现一次，范围为 1–8 列、1–6 行。 |
| `capabilities` | 是 | 字符串数组 | 见下方能力表。 |
| `options` | 否 | 1–8 个实例字段 | 开关、枚举、整数、文本、颜色。 |
| `nameEn` | 否 | 1–128 个字符 | 英文名称。 |
| `stackable` | 否 | 布尔值，默认 `true` | 填 `false` 禁止同位堆叠。 |
| `face` | 是 | 必须为 `face.json` | 包内布局入口。 |

### 尺寸

`spans` 决定组件可以被添加和调整为哪些尺寸。横向和纵向尺寸需要分别声明，例如 `[2,1]` 与 `[1,2]` 是两个独立尺寸。声明的尺寸集合必须完整表达可用形状，不能声明一个形状范围后再留下空洞。组件库只会展示声明过的尺寸。

建议至少为每个方向提供一个布局。尺寸较大时可以使用 `by-shape` 为 compact、row、column 和 block 提供不同布局。

### 能力

`capabilities` 等于所有尺寸、所有条件分支和配置字段使用的能力并集。多报、漏报或重复均会被拒绝。普通静态文本使用 `[]`。下文列出绑定、交互与 `face.rich` 的使用条件。组件不能自行创建定时器、通知、置顶窗口或后台进程。

## 3. face.json

最简单的布局是容器和文本节点。

```json
{
  "type": "column",
  "children": [
    {"type": "text", "bind": "clock.date", "style": "body"},
    {"type": "text", "bind": "clock.time", "style": "title", "when": "show-time"}
  ]
}
```

基础节点

- `column`：从上到下排列
- `row`：从左到右排列
- `text`：显示固定 `text` 或绑定数据 `bind`
- `by-shape`：按 `compact`、`row`、`column`、`block` 或 `default` 选择布局

### `by-shape` 规则

根节点使用 `by-shape` 时必须有 `default`，并且至少有一个形状分支。分支名称只允许 `compact`、`row`、`column`、`block`。宿主按当前网格形状选择最具体的分支，缺少对应分支时使用 `default`。`compact` 表示 1×1，`row` 表示横向尺寸，`column` 表示纵向尺寸，`block` 表示列和行都大于 1。

```json
{
  "type": "by-shape",
  "default": {"type": "text", "text": "默认"},
  "row": {"type": "text", "bind": "clock.time"},
  "column": {"type": "column", "children": [
    {"type": "text", "bind": "clock.hour"},
    {"type": "text", "bind": "clock.minute"}
  ]}
}
```

### 节点规则

- `text` 只能使用 `text` 或 `bind` 其中一个
- 固定文本为 1–128 个字符，不能包含控制字符
- `style` 可为 `title`、`body` 或 `caption`，省略时为 `body`
- `row` 和 `column` 有 1–4 个直接子节点。`when` 只能放在子节点上，每个容器都要保留至少一个无条件节点
- 布局深度最多 3 层，总节点数最多 16 个
- 未知字段、未知绑定和不支持的尺寸会导致包校验失败
- `face.json` 最大 16 KiB，`manifest.json` 最大 8 KiB

### 数据绑定

| 绑定 | 示例 | 说明 |
| --- | --- | --- |
| `clock.time` | `09:30` | 本地 24 小时时间 |
| `clock.hour` | `09` | 补零小时 |
| `clock.minute` | `30` | 补零分钟 |
| `clock.date` | `2026-12-19` | 按宿主语言格式化的本地日期 |

### 系统状态与宿主交互

先试[系统一览](../examples/vitro-system-card)。将整个目录导入原生设置中心，选择 2×1 或 2×2 查看 CPU 和内存，点击「内存详情」切换本实例的内存条。切到 1×2 查看音量并打开系统声音设置。对照[清单](../examples/vitro-system-card/manifest.json)和[布局](../examples/vitro-system-card/face.json)修改。

| `capabilities` 的值 | 使用条件 |
| --- | --- |
| `clock.minute` | `text.bind` 使用前述任一 `clock.*` 字段 |
| `system.usage` | `text.bind` 或 `progress.bind` 使用 `system.cpu`、`system.memory`、`system.disk`，分别为 CPU 使用率、物理内存占用率和 Windows 所在卷的空间占用率。`disk.free` 为该卷可用空间，单位 GiB |
| `system.status` | `text.bind` 或 `progress.bind` 使用 `system.battery` 或 `system.volume`，分别为剩余电量和音量。静音按 0 计算，电池或音频设备不可用时显示「—」和空条 |
| `image.png` | 使用 `image` 或 `backgroundImage`，包括已内嵌的 PNG |
| `host.actions` | 出现 `button` 节点，包括仅切换实例选项的按钮 |
| `weather.current` | `weather.temp`、`weather.high`、`weather.low` 返回当前温度、最高温和最低温，单位 °C，复用宿主天气服务 |
| `network.rates` | `network.down`、`network.up` 为宿主当前网络的下行和上行速率，原始单位 B/s，默认按 MiB/s 显示，活动时每秒采样 |
| `bluetooth.battery` | `bluetooth.battery` 读取宿主列表首个设备的电量比例，不提供设备标识 |
| `face.rich` | 扩展配置、样式、换算与交互，详见下节。`clock.world.Tokyo` 等世界时钟还需 `clock.minute`，使用宿主城市表中的英文名称 |

占用率、电量、音量在文本里默认显示为整数百分比。桌面复用宿主采样，活跃卡片需要 `system.usage` 时约每 2 秒采样 CPU 与内存，磁盘最多每 30 秒采样一次。电量和音量随宿主状态变化刷新。订阅按整包能力决定，切换形状或 `when` 只改变显示。组件库和打包预览使用固定系统示例值，浏览目录不会为每个包启动采样。

下面的 `face.json` 只需要 `"capabilities": ["system.status", "host.actions"]`。在支持新节点的 Vitro 版本上校验，发布前用 `widget-catalog` 核对宿主支持的能力。

```json
{
  "type": "box", "padding": 6,
  "children": [
    {"type":"column","gap":4,"children":[
      {"type":"icon","name":"sound"},
      {"type":"text","bind":"system.volume","style":"title"},
      {"type":"progress","bind":"system.volume"},
      {"type":"button","text":"声音设置","action":"sound.open"}
    ]}
  ]
}
```

| 节点 | 参数和布局规则 |
| --- | --- |
| `grid` | `children` 为 1–8 个子节点。必填整数 `columns` 为 1–4，按行从左到右填充等大格子，隐藏项不占位 |
| `box` | `children` 必须恰好包含一个子节点。所有容器都可写 `padding`（默认 0），`row`、`column`、`grid` 还可写 `gap`（默认 8）。两项范围均为 0–24 DIP，空间不足时自动缩小 |
| `spacer`、`divider` | 留空或沿分配区域的长边绘制分隔线。无需其他参数 |
| `icon` | `name` 只允许 `clock`、`calendar`、`battery`、`sound`、`system`、`settings`、`heart`、`star`。使用宿主字形，无需声明图片能力 |
| `image` | `src` 指定包内 PNG，保持比例居中。如 `{"type":"image","src":"assets/pulse.png"}` |
| `progress` | `value` 与 `bind` 二选一。固定值范围 0–1，例如 `{"type":"progress","value":0.75}`。接受数值数据源或数字选项 |
| `button` | 必填单行 `text`（1–128 个 UTF-16 代码单元）与 `action`。仅当前显示的按钮区域响应点击 |

`action` 支持 `clock.open`、`calendar.open`、`weather.open`、`sound.open`、`network.open`、`bluetooth.open`，分别打开时钟、日历、天气、声音设置、网络设置和蓝牙设置。`toggle:<key>` 切换开关，`cycle:<key>` 循环选择枚举。例如 `{"type":"button","text":"内存详情","action":"toggle:details"}` 需要在清单中定义 `details`。动作由宿主执行，不接受自定义 URI、文件路径、命令行或附加参数。

### 实例设置、样式和数据绑定

用[今日目标](../examples/vitro-daily-goal)试验配置，用[随身仪表](../examples/vitro-glance)查看数据绑定。清单继续使用 `minWidgetApi` 2。`capabilities` 必须覆盖整个包，包括暂时隐藏的节点和其他尺寸。发布前用目标宿主验证，早期 API 2 构建可能缺少某些能力。

在原生设置中心进入「小组件 → 实例设置」，找到屏幕和位置对应的卡片，点击「编辑」。可一次修改多个字段、恢复默认或取消。保存时会核对实例、位置、包版本、目录修订号和打开时的值。若卡片已经切换或在别处修改，请刷新后重试。桌面右键仍能直接操作开关和枚举。

清单 `options` 可省略，提供时为 1–8 个字段。每项都要有唯一的 `key`、`label` 和 `default`。键沿用组件 ID 的字符限制，可不含连字符。标签为 1–64 个 UTF-16 代码单元。以下示例是一个完整的清单片段。

```json
{
  "options": [
    {"key":"details","label":"显示详情","default":true},
    {"key":"mode","type":"choice","label":"状态","choices":["Read","Run","Rest"],"default":"Read"},
    {"key":"percent","type":"number","label":"完成度","min":0,"max":100,"default":72},
    {"key":"title","storageKey":"headline","type":"text","label":"标题","labelEn":"Title","default":"Daily goal"},
    {"key":"accent","type":"color","label":"强调色","default":"#39C9AD"}
  ]
}
```

| `type` | 默认值与校验 |
| --- | --- |
| `switch`，可省略类型 | JSON 布尔值 |
| `choice` | `choices` 提供 2–12 个不同的单行字符串，每项 1–64 个代码单元。默认值必须在其中 |
| `number` | `min`、`max`、`default` 都是整数，范围 −1,000,000 到 1,000,000，默认值在闭区间内 |
| `text` | 0–64 个代码单元，单行。不要存凭据或个人敏感数据 |
| `color` | `#RRGGBB`，支持大小写十六进制 |

**升级和回退**。`storageKey` 是稳定的存档键，默认为 `key`。从旧版 `headline` 改名为 `title` 时，保留 `"storageKey":"headline"` 并将布局绑定改为 `option.title`。存档用旧键读写，回退后仍能看到新版所做的修改。存档键在包内也必须唯一。无效值按默认值展示，未声明的字段保留。类型或含义不兼容时使用新存档键，宿主不会执行插件迁移脚本。

**语言**。清单的 `nameEn` 和选项的 `labelEn` 在加载英文目录时使用，固定文本和按钮的 `textEn` 在英文界面绘制时使用。缺少翻译时回退到 `name`、`label`、`text`。选择值和键不翻译。当前支持默认语言与英语。

**扩展能力**。非开关设置、不同于 `key` 的 `storageKey`、`option.*`、`equals`、`cycle:`、世界时钟及下述样式、数值处理与动画字段均须声明 `face.rich`。`textEn` 也需要它。`nameEn` 和 `labelEn` 不单独触发该能力。仅使用普通布局、开关或基础绑定时不要多报。

| 使用位置 | 可用字段 |
| --- | --- |
| 文本 | `font` 取 `ui`、`mono` 或 `serif`，`fontSize` 取 10–96 DIP，`bold` 为布尔值，`align` 取 `left`、`center` 或 `right` |
| 文本、图标、按钮、进度条 | `color` 接受固定 `#RRGGBB` 或颜色选项引用 `option.accent`。`progress` 可用 `ring: true` 画圆环 |
| 四种容器 | `background` 为底色，`gradientTo` 为纵向渐变终点，`radius` 为底色圆角 0–48 DIP，后两项要求已有底色。`backgroundImage` 居中铺满并裁剪，覆盖底色，与 `image` 共用 PNG 预算，另需 `image.png` |
| 条件显示 | 子节点 `when` 引用开关键，或同时提供 `equals` 字符串与配置值精确匹配。开关比较用 `"0"` 或 `"1"`。每个容器至少有一个无条件子节点 |
| 数据与动画 | `text.bind` 可用 `option.<key>` 显示任一字段。数字字段也能驱动 `progress`。数值文本、进度条或带 `when` 的子节点可用 `animate: true` 开启约 180 ms 插值或淡入淡出。关闭系统动画时直接切换，静态预览跳过动画 |

**格式与换算**。数值绑定先乘 `multiply` 再加 `add`，两项默认 1 和 0，绝对值上限均为一百万。文本可用 `decimals` 指定 0–3 位小数、`suffix` 指定最多 16 个代码单元的后缀。显式设置任意换算或格式字段后使用原始数值，省略的小数位与后缀分别为 0 和空字符串。占用率、电量、音量的原始范围是 0–1。进度条将结果限制在 0–1，缺数据时显示空条，文本显示「—」。

```json
{
  "type":"column",
  "children":[
    {"type":"text","bind":"weather.temp","multiply":1.8,"add":32,"decimals":1,"suffix":"°F"},
    {"type":"progress","bind":"option.percent","multiply":0.01,"ring":true,"animate":true},
    {"type":"button","text":"切换","textEn":"Next","action":"cycle:mode"},
    {"type":"text","text":"休息中","when":"mode","equals":"Rest","animate":true}
  ]
}
```

这段布局配合上面的选项使用，声明 `["weather.current","host.actions","face.rich"]`。`cycle:mode` 按清单顺序循环，最后一项回到第一项，只有当前实例改变。

### 图片导入与发布

1. 将 PNG 放在源目录的 `assets/` 下。文件名为符合组件 ID 字符规则的单段小写名称加 `.png`，禁止设备名、子目录、路径跳转、链接和网络地址。所有分支合计最多 4 个图片节点，每张不超过 10 KiB，宽高各 1–256 像素。
2. 文件夹导入和开发工具会把图片转为 `data:image/png;base64,...`，源文件保持原样。原始和内嵌后的 `face.json` 均须满足 16 KiB 上限。若超限，请缩小图片或改用 `icon`。宿主在准备布局时解码，实例共享只读布局，重启后无需原始目录。
3. 直接发送 `widget-package` 或制作分发 ZIP 时，使用工具生成的 `plugins/<id>/<version>/manifest.json` 与 `face.json`，ZIP 根目录仍只有这两个文件。不要把含 `assets/` 相对路径的源布局直接发给 Core。确认发布工具已使用支持图片的宿主版本，并打包处理后的布局。

## 4. 验证与安装

在仓库根目录运行下列 PowerShell 命令。将工具路径换成与目标 Vitro 版本匹配的可信工具构建。此仓库不捆绑原生程序。

```powershell
$tool = 'D:\path\to\widget_package_tool.exe'
python tools/preview.py examples/vitro-daily-goal --tool $tool --once
if ($LASTEXITCODE) { throw 'Validation failed' }
python tools/preview.py examples/vitro-daily-goal --tool $tool
```

保存后预览会刷新，可切换清单中的尺寸。工具要求 Python 3.10+，窗口模式需要 Tk。也可直接用原生工具导出所有尺寸，生成的 PNG 位于新目录根部。

```powershell
$out = Join-Path $env:TEMP ('vitro-widget-check-' + [guid]::NewGuid().ToString('N'))
& $tool --preview $out ./examples/vitro-system-card
if ($LASTEXITCODE) { throw 'Preview failed' }
```

在独立测试环境的原生设置中心导入样例目录，逐一测试每个尺寸的拖放、设置、更新、停用和卸载。预览不会安装组件。更多操作见[开发指南](DEVELOPMENT.md)。

常见失败包括 `unsupported manifestVersion or minWidgetApi`、`invalid or non-contiguous spans`、`unsupported capabilities`、`unknown node type`、`unsupported binding` 和 `face rejected`。修复包后递增版本并重新导入，不要覆盖已经发布的版本目录。

## 5. 宿主行为

- 宿主负责液态玻璃、外框、圆角、缩放、前景色、网格布局和拖放
- 组件只绘制内容，不要自绘窗口背景或常驻阴影
- 组件库预览使用合成数据，不创建桌面实例
- 预览按需请求，列表预览长边最多 384 px，详情预览长边最多 640 px
- 组件隐藏、停用、断屏或卸载时必须能安全恢复
- 包文件在注册和首次使用时校验，运行中的绘制不应访问磁盘
- 组件包不能执行脚本、加载 DLL、启动进程或改变其他软件状态

## 6. 版本与兼容

- 修正文案或布局时递增 patch 版本
- 增加兼容尺寸时至少递增 minor 版本
- 删除已发布尺寸、改变选项含义或改变数据绑定时递增 major 版本
- 不要复用已发布版本号
- 保留旧选项键，废弃选项时在新版本中继续接受并说明迁移方式
- 已安装旧组件无法满足新版本尺寸时，宿主拒绝更新并保留原版本
- 包损坏、缺失文件或撤销版本不会覆盖用户已有布局，组件会保留占位或继续使用旧版本
