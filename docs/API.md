# Vitro Widgets API 2

## 1. 包结构

```text
my-widget/
├── manifest.json
└── face.json
```

两个文件必须是 UTF-8 JSON。包目录名不参与组件身份判断，`manifest.json` 的 `id` 才是稳定身份。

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
  "face": "face.json"
}
```

### 必填字段

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `id` | string | 稳定 ID。发布后不要更改。建议使用小写 kebab-case。 |
| `version` | string | 三段数字版本，例如 `1.0.0`。 |
| `manifestVersion` | number | 当前为 `1`。 |
| `minWidgetApi` | number | 当前为 `2`。 |
| `name` | string | 展示名称。 |
| `spans` | array | 支持的网格尺寸，格式为 `[cols, rows]`。 |
| `capabilities` | array | 数据能力声明。没有数据依赖时使用 `[]`。 |
| `face` | string | 包内布局文件名，通常为 `face.json`。 |

### 尺寸

`spans` 决定组件可以被添加和调整为哪些尺寸。横向和纵向尺寸需要分别声明，例如 `[2,1]` 与 `[1,2]` 是两个独立尺寸。尺寸最多 4×4，单个包最多声明 12 种尺寸。

### 能力

当前公开能力为 `clock.minute`。声明后宿主以分钟为单位刷新组件。组件不能自行创建定时器、通知、置顶窗口或后台进程。

### 实例选项

`options` 是布尔开关清单。`key` 发布后保持稳定，`default` 必须是布尔值。布局只保存偏离默认值的覆盖项，组件作者不直接读写布局文件。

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
- `by-shape`：按 compact、row、column、block 或 default 选择布局

规则：

- `text` 只能使用 `text` 或 `bind` 其中一个
- `style` 可为 `title`、`body` 或 `caption`
- `when` 只能引用 manifest 中声明的布尔选项
- 每个容器最多 4 个直接子节点
- 布局深度最多 3 层
- 每个条件容器至少保留一个无条件内容
- 未知字段、未知绑定和不支持的尺寸会导致包校验失败

### 数据绑定

| 绑定 | 示例 | 说明 |
| --- | --- | --- |
| `clock.time` | `09:30` | 本地 24 小时时间 |
| `clock.hour` | `09` | 补零小时 |
| `clock.minute` | `30` | 补零分钟 |
| `clock.date` | `2026-12-19` | 按宿主语言格式化的本地日期 |

## 4. 宿主行为

- 宿主负责液态玻璃、外框、圆角、缩放、前景色、网格布局和拖放
- 组件只绘制内容，不要自绘窗口背景或常驻阴影
- 组件库预览使用合成数据，不创建桌面实例
- 预览按需请求，列表预览长边最多 384 px，详情预览长边最多 640 px
- 组件隐藏、停用、断屏或卸载时必须能安全恢复
- 组件包不能执行脚本、加载 DLL、启动进程或改变其他软件状态

## 5. 点击和设置

当前 API 2 公开包格式只描述静态布局和布尔实例选项。复杂独立设置页、任意点击动作和独立进程插件暂未开放。需要新的宿主能力时，请先提交 Issue 说明场景、数据模型、权限边界和性能预算，不要私自扩展字段。
