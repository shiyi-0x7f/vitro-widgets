# Vitro Widgets API 2

## 1. 包结构

```text
my-widget/
├── manifest.json
└── face.json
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
| `capabilities` | 是 | `[]` 或 `["clock.minute"]` | 声明宿主数据刷新能力。 |
| `options` | 否 | 最多 8 个布尔开关 | 开关键和默认值发布后应保持兼容。 |
| `stackable` | 否 | 布尔值，默认 `true` | 填 `false` 禁止同位堆叠。 |
| `face` | 是 | 必须为 `face.json` | 包内布局入口。 |

### 尺寸

`spans` 决定组件可以被添加和调整为哪些尺寸。横向和纵向尺寸需要分别声明，例如 `[2,1]` 与 `[1,2]` 是两个独立尺寸。声明的尺寸集合必须完整表达可用形状，不能声明一个形状范围后再留下空洞。组件库只会展示声明过的尺寸。

建议至少为每个方向提供一个布局。尺寸较大时可以使用 `by-shape` 为 compact、row、column 和 block 提供不同布局。

### 能力

当前公开能力为 `clock.minute`。声明后宿主以分钟为单位刷新组件。绑定了时钟数据时必须声明该能力。没有数据绑定的静态组件使用 `[]`。组件不能自行创建定时器、通知、置顶窗口或后台进程。

### 实例选项

`options` 是布尔开关清单。每项必须恰好包含 `key`、`label`、`default` 三个字段。`key` 只能使用合法组件 ID 字符，发布后保持稳定。`default` 必须是布尔值。布局只保存偏离默认值的覆盖项，组件作者不直接读写布局文件。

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

支持的节点：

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
- `when` 只能引用 manifest 中声明的布尔选项，并且只能放在文本节点上
- 每个容器必须有 1–4 个直接子节点，至少一个子节点不能带 `when`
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

## 4. 验证与安装

使用与目标 Vitro 版本相同的开发构建验证。仓库本身不捆绑 Core。安装前先在隔离目录中检查：

```powershell
$build = 'D:\path\to\vitro-desktop\native\build\development'
$demo = Join-Path $env:TEMP ('vitro-widget-check-' + [guid]::NewGuid().ToString('N'))
& "$build\tests\widget_package_tool.exe" $demo `
  'D:\path\to\my-widget'
& "$build\tests\desktop_widgets_lifecycle_tests.exe" `
  --gtest_filter='DesktopWidgetsLifecycleTest.RuntimeTypePreviewAddResizeReloadAndRemove' `
  --development --data-dir $demo
```

验证工具会读取两个文件、检查身份、版本、尺寸、布局和包限制，并拒绝重复 ID 或已存在的输出目录。实际组件库验证应使用新的隔离数据目录，不能指向日常用户数据。导入后逐一预览 `spans` 中的尺寸，再测试拖放、实例开关、停用和卸载。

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

## 7. 点击和设置

当前 API 2 公开包格式只描述静态布局和布尔实例选项。复杂独立设置页、任意点击动作和独立进程插件暂未开放。需要新的宿主能力时，请先提交 Issue 说明场景、数据模型、权限边界和性能预算，不要私自扩展字段。
