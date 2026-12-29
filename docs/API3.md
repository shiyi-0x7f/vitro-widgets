# Vitro Widgets API 3 · 交互画布

**Vitro Desktop Windows x64 正式版支持 API 3 和 `canvas-v1`**，可以直接用已安装的 `Vitro.exe` 开发和调试，无需另找开发版或编译宿主。本文以 0.2.0 正式构建和仓库的[坐标板](../process-examples/canvas-pad)为例。插件负责业务逻辑与绘图指令，Vitro 管理窗口、焦点、缩放、绘制与进度保存。

**API 3 不限编程语言。** 可以用 C++ SDK，也可以用 Rust、C#、Go 等语言自行实现[进程通信协议](#其他语言的线协议)。以下 C++ 工具链只用于编译坐标板示例。

已有可信的插件包可直接看[安装到日常桌面](#安装到日常桌面)。开发新插件建议先在独立目录试运行。

## 正式版开发

### 选择语言与准备测试目录

所有语言都使用[同一份清单格式](#包与清单)。把 `process-manifest.json` 和入口程序放在测试目录的 `process-plugins\<id>\` 下。`entry` 指向包内的 Windows `.exe`，不能直接填写脚本路径。宿主会核对管道服务端的 PID 和可执行文件路径，因此必须由入口进程本身提供管道服务，不能转交给另一个子进程。

在 PowerShell 中设置以下变量。自定义安装时将 `$vitro` 改为实际路径。运行 C++ 示例时，先打开已加载 x64 MSVC 环境的 PowerShell，进入本仓库根目录。

```powershell
$vitro = Join-Path $env:LOCALAPPDATA 'Programs\Vitro\Vitro.exe'
if (!(Test-Path -LiteralPath $vitro -PathType Leaf)) { throw 'Check the path to Vitro.exe' }
(Get-Item -LiteralPath $vitro).VersionInfo.ProductVersion

$data = Join-Path $env:LOCALAPPDATA 'VitroCanvasLab'
```

使用其他语言时，按[启动参数与消息格式](#其他语言的线协议)实现 Windows 消息模式命名管道和 UTF-8 JSON 通信。先验证 `hello → ready`，再处理 `canvas.v1` 和 `shutdown`。用所选语言的工具生成入口程序，准备好包后直接进入[隔离调试](#隔离调试)。

### 可选示例：用 C++ 编译坐标板

以下命令需要 Visual Studio 2022 的「使用 C++ 的桌面开发」和 Windows SDK。确认 `cl.exe` 可用，在上面的 PowerShell 窗口中继续执行。

```powershell
$dir = Join-Path $data 'process-plugins\canvas-pad'
New-Item -ItemType Directory -Force -Path $dir -ErrorAction Stop | Out-Null
cl.exe /nologo /std:c++20 /EHsc /utf-8 /O2 /MT /I sdk process-examples/canvas-pad/main.cpp "/Fo:$data\pad.obj" "/Fe:$dir\pad.exe" windowsapp.lib advapi32.lib
if ($LASTEXITCODE) { throw 'Build failed' }
Copy-Item -LiteralPath 'process-examples\canvas-pad\process-manifest.json' -Destination $dir -ErrorAction Stop
```

编译后，`$dir` 内应直接包含 `pad.exe` 和 `process-manifest.json`。请为自己的插件另取目录和 `id`，同步修改名称、`entry` 和编译输出。[示例源码](../process-examples/canvas-pad/main.cpp) 中的 `render` 处理输入并返回画面和状态，[单头文件 SDK](../sdk/canvas.hpp) 负责管道、握手和序列化。示例与 SDK 按仓库 [LICENSE](../LICENSE) 授权。

## 隔离调试

先退出正在运行的 Vitro 和设置中心。Vitro 使用单实例锁，指定不同目录也不能同时启动两份。用同一份正式版运行以下命令。

```powershell
& $vitro --development --data-dir $data
```

`--development` 为本次启动启用开发模式，`--data-dir` 指向测试数据的绝对路径。两个参数一起使用，单独传 `--data-dir` 在普通启动时会被忽略。测试实例从 `%LOCALAPPDATA%\VitroCanvasLab\process-plugins` 读取包，布局和插件存档也留在测试目录。**目录隔离不提供安全沙箱**，仅运行可信程序。

启用桌面小组件，打开小组件库并按清单中的名称找到插件。以坐标板为例，可按以下步骤验证。

1. 将「交互画布 · 坐标板」以 2×2 拖到桌面。预览时不会启动 `pad.exe`，放下后应出现深蓝色坐标板。
2. 从初始状态开始，点击、滑动、按一次方向键，计数应为 3。按空格居中，按 Esc 退出焦点。
3. 调整尺寸并再添加一张，确认两张卡片独立计数。等待一秒后退出，用相同的 `$data` 和启动命令重开，检查位置和计数是否保留。
4. 更新清单或重新编译前先退出测试实例，避免 EXE 被占用。重复运行编译命令会替换测试目录下的示例文件。结束测试后退出，正常从开始菜单启动 Vitro 即可回到日常桌面。

## 安装到日常桌面

只需安装现成插件时无需编译工具。退出 Vitro，把可信包解压到 `%LOCALAPPDATA%\Vitro\process-plugins\<id>\`。确保该层直接包含 `process-manifest.json` 和 `entry` 指向的程序，保留包内资源路径。不要双击插件 EXE，也不要用 API 2 的 JSON 导入器。

如果刚完成上面的坐标板测试，可在原 PowerShell 中执行以下命令，只复制插件包，保留两套独立的配置与存档。

```powershell
$root = Join-Path $env:LOCALAPPDATA 'Vitro\process-plugins'
$target = Join-Path $root 'canvas-pad'
if (Test-Path -LiteralPath $target) { throw 'Already installed. Back up the existing package first.' }
New-Item -ItemType Directory -Force -Path $root -ErrorAction Stop | Out-Null
Copy-Item -LiteralPath $dir -Destination $target -Recurse -ErrorAction Stop
& $vitro
```

正常启动后打开小组件库，选择插件尺寸并拖到桌面。找不到时，核对当前启动目录和清单，避免把包放成 `canvas-pad\canvas-pad\process-manifest.json`。更新时先退出 Vitro，备份旧包到扫描目录之外，再用完整新包替换同一 `id` 的目录。保留 `process-data\<id>` 下的存档。

## 包与清单

以 [坐标板清单](../process-examples/canvas-pad/process-manifest.json) 为模板。每个包独占 `<数据目录>/process-plugins/<id>/`，清单为 UTF-8 `process-manifest.json`，最多 16 KiB。使用 [Draft 7 Schema](../schemas/process-manifest.schema.json) 检查结构，宿主还会校验磁盘文件、字符长度和尺寸连续性。禁止额外字段，包括 `$schema`。

| 字段 | 规则 |
| --- | --- |
| `api`、`manifestVersion`、`surface` | 交互卡片分别填 `3`、`1`、`"canvas-v1"`。省略 surface 会走音乐快照。 |
| `id`、`version`、`name` | id 为小写字母和数字组成的多段短横线名称，最多 64 字符。三段数字版本，每段 1 至 6 位，无多余前导零。名称 1 至 128 个 UTF-16 代码单元。 |
| `entry` | 包内相对路径，后缀 `.exe`。所有包路径禁止绝对路径、上级目录和重解析点。 |
| `spans` | 公开 Schema 要求 `[列,行]` 不重复，列 1 至 8，行 1 至 6。单格、横条、竖条、多行多列分别声明。条形长度连续，多行多列组成完整矩形，例如 2×2 到 3×3 要列出四种组合。宿主不会把横向声明自动变成纵向尺寸。 |
| `icon`、`preview` | 可选包内 PNG，各边最多 256 像素，分别最多 512、256 KiB。只用于静态展示。 |
| `stackable`、`memoryLimitMiB` | `stackable` 默认 `true`。填 `false` 禁止同位堆叠，但仍可作为区域中的一个位置。内存上限可选整数 64 至 2048，默认 256。 |
| `permissions`、`arguments` | 普通游戏用空权限。可声明 `media.session`、`notifications`、`network`、`files`，不可重复。声明不代表提供对应服务。可选启动参数最多八个，各 1 至 128 字符，加引号后总长最多 1024。`--vitro-widget-storage` 由宿主保留。 |
| `openData` | 仅适用于 `canvas-v1`，可选 `clock` 和 `media.session`，每项最多一次。媒体绑定还必须声明 `media.session` 权限。 |

仅运行可信本地代码。插件以当前用户运行，独立进程和内存限制不提供文件或网络沙箱。不要存储令牌、读取其他插件数据、安装全局键盘钩子或自行覆盖桌面窗口。

## 编程模型

下文用 C++ SDK 的类型和函数说明画布行为。其他语言可直接处理[协议消息](#其他语言的线协议)，无需链接 SDK。

C++ 示例的入口 `int wmain(int argc, wchar_t** argv)` 调用 `vitro_widgets::run(argc, argv, render)`。回调签名为 `Frame render(const View& v)`。每次先恢复 `v.state`，处理一个事件，返回完整画面和新的 `Frame::state`。初始状态为空。无变化也要原样返回存档，空串表示清除。建议带格式版本并校验范围。状态是明文字符串，最多 4096 个 UTF-16 代码单元，不含 U+0000 到 U+001F。宿主合并写入布局，约 800 ms 后落盘。异常断电可能损失最近一次操作，移除实例会移除对应进度。

同包共享一个进程，按 `v.instance` 区分。不要把棋盘或得分放在跨实例的全局变量。插件可以完全无状态。每次 `view` 必须能单凭输入重绘。隐藏实例停止接收请求，最后一张隐藏或移除时宿主关闭子进程。重新显示、重启或进程恢复都会收到新的 `view`。不保证单独收到隐藏事件。

### 插件存档与开放数据

桌面宿主在实际启动插件时创建 `<数据目录>/process-data/<id>/`。列目录和预览不会创建存档。插件无需声明 `files` 即可在这里保存共享偏好、最高分和缓存。同一 ID 升级或移除桌面实例后，文件仍保留。请确认更新包的来源，避免把存档放在升级时会被替换的安装目录。

在 `wmain` 中调用 `storage_directory(argc, argv)` 获取路径，避免推算宿主目录。旧宿主未传入该参数时函数返回 `std::nullopt`，此时可继续使用 `View::state`。文件格式和迁移由插件负责，请限制缓存大小，并将磁盘读写放在绘制回调之外。

```cpp
const auto directory = vitro_widgets::storage_directory(argc, argv);
if (directory) {
    const auto file = *directory / L"best-score.txt";
    // 正式实现应校验文件内容，并用临时文件替换避免半写入。
}
```

按需把 `openData` 加入进程清单。只需要时钟时可省略媒体绑定及权限；仅声明 `permissions` 不会收到开放数据。用户可在设置中心按包开关权限（重新加载或重启后生效），被拒绝或单实例关闭媒体注入时不再下发对应字段。

```json
{
  "surface": "canvas-v1",
  "permissions": ["media.session"],
  "openData": ["clock", "media.session"]
}
```

| SDK 字段 | 画布请求中的只读字符串 | 含义 |
| --- | --- | --- |
| `v.localTime` | `open.clock.iso` | 本地时间 `YYYY-MM-DDTHH:mm:ss`（无时区偏移）。在请求时取值，需要定时刷新时设置 `nextMs` |
| `v.media->active` | `open.media.active` | `"1"` 表示有可展示会话（暂停时也可能为真），`"0"` 表示无会话且下方文本为空 |
| `v.media->title`、`v.media->artist` | `open.media.title`、`open.media.artist` | 标题、作者，各最多 256 个 UTF-16 代码单元 |
| `v.media->app` | `open.media.app` | 应用显示名，最多 128 个 UTF-16 代码单元 |

未订阅或未授权的字段在 SDK 中为 `std::nullopt`，读取前请先判空（如 `if (v.media && v.media->active)`）。公开媒体字段变化会唤醒可见画布，封面和时间轴变化不会单独唤醒。绘制文本时仍需遵守 128 个 UTF-16 代码单元的指令限制。宿主未开放任意文件读取、配置遍历、媒体控制或通用网络代理，`network`、`files` 仅作能力声明。

| View 字段 | 含义 |
| --- | --- |
| `width, height` | 画布可用整数 DIP，原点在内容左上，向右、向下为正。顶部 18 DIP 已扣除。绘制和命中共用这个坐标系，不要再乘 DPI。底角约 30 DIP 是宿主缩放区，避开关键按钮。区域和堆叠不会改变实例的局部坐标。 |
| `dpi, focused` | 屏幕 DPI、是否获得键盘焦点。失焦时可暂停逻辑计时。 |
| `event = view` | 首次显示、尺寸、DPI、焦点或订阅的媒体字段变化。只重绘，不重复执行操作。 |
| `event = tap / swipe` | 左键抬起时发送。`x,y` 是起点，`endX,endY` 是终点，裁到画布内。横纵位移绝对值之和小于 6 DIP 为 tap。滑动可用位移较大的轴判断方向。 |
| `event = key` | `key` 为 `Left Right Up Down W A S D Enter Space` 之一。点击画布获得焦点，按 Esc 或切换窗口释放。无全局按键、长按重复或任意字符输入。 |
| `event = timer` | 上一次请求的单次唤醒。每次返回重新决定是否继续。 |
| `event = menu` | 右键选中插件菜单项。`menuAction` 是动作 ID，不要求键盘焦点。 |

`Frame` 按调用顺序绘制，后画的覆盖先画的。下面的 `Box` 使用 `{x,y,width,height}`。坐标在 0 至 4096 内，宽高至少 1，超出画布的部分会裁剪。颜色为不透明 `0xRRGGBB`。

```cpp
vitro_widgets::Frame f;
f.state = v.state;
f.durationMs = 150;
vitro_widgets::Box from{20, 20, 56, 56}, to{80, 20, 56, 56};
f.rect(to, 0x2c536f, 12, from);
f.text(to, L"8", 0xffffff, 24, from);
return f;
```

- `rect(box, rgb, radius, from)` 绘制圆角矩形，半径 0 至 128，默认 0。`text(box, label, rgb, size, from)` 居中绘制半粗文字，字号 6 至 128，文字 1 至 128 个 UTF-16 代码单元，无控制字符。
- `from` 可省略。提供时宿主按 `durationMs` 从起始框缓动到目标框，0 至 500 ms。位移和缩放无需逐帧 IPC。一次返回 1 至 128 条指令。
- `nextMs` 默认为 0，静止时不轮询。需要逻辑时钟时设置 50 至 60000 的整数毫秒值。它是最早唤醒时间，不保证固定帧率。新响应替换上次计划。输入队列每实例最多 16 个，超出丢弃新输入，失焦或改尺寸可能清除积压事件。
- 画布请求超时预算 250 ms。避免在回调中等待网络、磁盘或睡眠。无效格式、超时或异常退出会触发进程恢复，连续失败后停止自动重试。修复后隐藏全部实例再显示或重启 Vitro。

## 尺寸、DPI 与桌面布局

宿主以 DIP 作为 API 3 的唯一布局单位。`width`、`height` 和输入坐标都已经扣除屏幕缩放，插件只按这些值排版。`dpi` 只用于字体、图像或像素资源选择，96 表示 100% 缩放。尺寸或 DPI 变化会重新发送 `view`，插件应从当前 `state` 完整重绘，不缓存物理像素尺寸。

例如 2×2 和 3×2 的画布分别为 344×326 和 524×326 DIP。横条 2×1 是 344×146，竖条 1×2 是 164×326。顶部手柄已扣除。100% 切换到 150% 时，`dpi` 从 96 变为 144，同尺寸的宽高不变。可选尺寸还受工作区、空位及绘制预算限制。

用坐标板验证布局时，先将测试副本清单中的 `"stackable": false` 改成 `true`，再按上面的隔离调试命令启动 Vitro。

1. 放置两张同尺寸坐标板，点出不同计数。按住 Shift 拖动顶部手柄到另一张上，目标卡保持在前面。各层都必须允许堆叠且支持目标尺寸。
2. 用滚轮或右侧悬停箭头切换。右侧中线附近约 22×80 DIP 留给宿主控件。隐藏层没有独立窗口，也不再接收新画布请求。切回时按保存的 `state` 重绘。
3. 按住 Ctrl 拖到另一张卡上编组，移动整组再重启。每个位置使用自身尺寸，组内空隙也占位。需要单独改尺寸时先移出堆叠或解除编组。

宿主用 `processPackage` 定位包，用 `instanceId` 区分实例，保存各层顺序、状态和实例授权。包缺失或不兼容时保留位置，恢复兼容包后重新加载布局。插件无需读取桌面布局文件。

## 其他语言的线协议

启动参数依次为 `--vitro-widget-plugin <pipe> <id> <version> --generation <n> --parent-pid <pid>`，宿主随后传入 `--vitro-widget-storage <绝对目录>`，末尾可附清单参数。插件是命名管道服务端，按给定名称创建本用户专用双向消息管道，拒绝远程客户端并校验来访 PID。宿主检查实际进程身份。约 5 秒内连接。每条消息单次写入 UTF-8 JSON，无 BOM、无长度前缀、无换行分隔。最大 256 KiB，按消息边界完整读取。

1. 宿主发送 `hello`，插件原样回显路由字段并把 `type` 改为 `ready`。
2. 宿主发送 `action`，`action` 字段为 `canvas.v1`。回显 `protocol`、`requestId`、`generation`、`permissions`、`packageId`、`instanceId` 和 `action`，`type` 改为 `ack`，替换 `values`。编号按请求取值。`values` 内所有值均为字符串。
3. 宿主发送 `shutdown`，回显路由字段并改为 `ack`，立即退出。管道断开也应退出。不要主动推送消息。

一次请求及响应如下，实例名和代次仅作示例。

```json
{"protocol":1,"type":"action","requestId":2,"generation":7,"permissions":0,"packageId":"canvas-pad","instanceId":"a","action":"canvas.v1","values":{"width":"344","height":"326","dpi":"96","focused":"1","event":"key","key":"Right","menuAction":"","x":"0","y":"0","endX":"0","endY":"0","state":"7"}}
```

```json
{"protocol":1,"type":"ack","requestId":2,"generation":7,"permissions":0,"packageId":"canvas-pad","instanceId":"a","action":"canvas.v1","values":{"state":"8","frame":"{\"items\":[[\"rect\",80,20,56,56,2904943,12,20,20,56,56],[\"text\",80,20,56,56,16777215,24,\"8\",20,20,56,56]],\"durationMs\":150,\"nextMs\":0}"}}
```

`frame` 是紧凑 JSON 字符串，最多 32768 个 UTF-16 代码单元，必须包含且仅包含 `items`、`durationMs` 和 `nextMs`。指令数组的字段顺序为 `["rect",x,y,w,h,rgb,radius]` 或 `["text",x,y,w,h,rgb,size,label]`，可在末尾追加四个起始框数值。事件不适用的键名和 `menuAction` 为空串、坐标为 0，`focused` 取 `"1"` 或 `"0"`。已订阅且获准的 `openData` 会在请求 `values` 中附加 `open.clock.iso` 或 `open.media.*` 字段。

## 第三方右键菜单

`Frame` 可附带最多 16 个菜单项，最多三层嵌套。每项使用稳定的 `id`、显示用 `label`、可选的 `enabled` 和 `children`。菜单项的 `id` 只会作为动作 ID 回传给同一插件，不能声明宿主命令、URI 或可执行文件。插件在一次画布响应中返回 `menu` 后，用户右键该卡片即可看到它。

```cpp
Frame render(const View& v)
{
    Frame f;
    f.state = v.state;
    if (v.event == L"menu")
        f.state = v.menuAction == L"new-game" ? L"" : v.menuAction;
    f.menu({{L"new-game", L"新游戏"}, {L"difficulty", L"难度", true,
        {{L"easy", L"简单"}, {L"hard", L"困难"}}}});
    f.rect({0, 0, double(v.width), double(v.height)}, 0x203958, 16);
    return f;
}
```

点击菜单后宿主发送一个普通 `canvas.v1` 请求，`View::event` 为 `menu`，`View::key` 为空，`View::state` 保持原值，`View::menuAction` 为被点击的动作 ID。禁用项不会发送请求。菜单 ID 在同一帧中必须唯一，标签和 ID 最多 64 个 UTF-16 代码单元，控制字符和未知字段会使整帧被拒绝。

其他语言在 `ack` 的 `values` 内与 `frame`、`state` 并列返回可选的 `menu` 字符串，内容为 JSON 数组，最多 4096 个 UTF-16 代码单元。每帧替换菜单，省略即清除。旧宿主只接受两个字段，使用前请确认目标版本支持菜单。ID 限 `[A-Za-z0-9_.-]{1,64}`，标签不能留空。`enabled` 默认为 true，父项禁用时子项也禁用。`children` 如提供须为非空数组，父项也计入 16 项上限。

宿主还会在第三方组件的右键菜单中提供“打开插件目录”和“重新加载插件”。前者打开安装目录，后者重启同包所有可见实例共享的进程，保留桌面布局和已返回的实例状态。重载沿用原启动配置，不重新读取清单。两项由宿主处理，插件不能覆盖或隐藏。

## 排查与交付

- 库里找不到包时，检查数据目录、文件名、入口、版本、尺寸集合与目标版本是否支持该 surface。仅预览图不代表程序已经运行。
- 卡片显示不可用时，检查管道身份、请求回显、超时、预算和必填字段。C++ SDK 退出码 2 为启动参数，3 为断管，4 为身份字段，5 为消息顺序，6 为写入或超长，7 为 WinRT 错误，8 为其他标准异常。
- 提交复现时附 Vitro 版本、启动方式、插件清单、尺寸、DPI、操作步骤和预期结果。不要上传真实用户存档或本机路径。

### 给游戏开发 Agent 的任务说明

遵循用户指定的编程语言，未指定时沿用项目现有语言。根据公开的 `docs/API3.md` 和 `schemas/process-manifest.schema.json` 开发。C++ 可使用 `sdk/canvas.hpp` 和坐标板示例，其他语言直接实现进程通信协议。使用已安装的 Vitro Windows x64 正式版，按上文添加 `--development --data-dir` 参数进行隔离调试。禁止打开、搜索或依赖宿主私有源码、内部测试和构建配置。独立实现自己的游戏包，先测试规则和存档，再使用隔离数据目录实测安装、拖放、焦点、键盘、滑动、动画、重新开始、不同尺寸、双实例隔离、隐藏恢复和重启续玩。交付可复现编译步骤、源文件、清单、可加载目录与实测记录。记录协议无法实现的需求，勿修改宿主。
