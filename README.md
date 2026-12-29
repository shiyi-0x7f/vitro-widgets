# Vitro Widgets

公开的小组件开发文档与免费样例。

**Vitro Desktop Windows x64 正式版支持 API 3 独立进程插件。** 使用已安装的 `Vitro.exe` 即可运行交互画布。先看[正式版开发](docs/API3.md#正式版开发)、[隔离调试](docs/API3.md#隔离调试)或[安装到日常桌面](docs/API3.md#安装到日常桌面)。

API 3 不限编程语言。C++ 可使用仓库提供的单头文件 SDK。Rust、C#、Go 等语言可按[进程通信协议](docs/API3.md#其他语言的线协议)实现包内入口 `EXE`，由该进程直接与 Vitro 通信。

只需要声明式布局与系统数据绑定时可选 API 2。组件使用声明式 `manifest.json` 和 `face.json`，由 Vitro Core 负责校验、渲染、布局、实例配置和生命周期管理。

## 仓库内容

- `docs/API3.md`：API 3 独立进程交互画布开发手册、线协议、开放数据与右键菜单
- `sdk/canvas.hpp`：API 3 单头文件 C++ SDK
- `schemas/`：API 2 清单/布局 Schema 与 API 3 进程清单 Schema
- `process-examples/`：API 3 独立进程画布示例（[坐标板](process-examples/canvas-pad)）
- `docs/API.md`：API 2 清单、数据格式、尺寸和能力说明
- `docs/DEVELOPMENT.md`：本地验证、调试和发布建议
- `examples/`：可直接导入的 API 2 免费样例
- `.github/`：Issue 表单、Pull Request 模板和贡献规范

## 选择一个 API 2 样例

| 样例 | 可以验证的功能 |
| --- | --- |
| [系统一览](examples/vitro-system-card) | 横竖布局、本地 PNG、音量与实例开关 |
| [今日目标](examples/vitro-daily-goal) | 五种配置、圆环、渐变、条件与按钮 |
| [随身仪表](examples/vitro-glance) | 天气、网络、磁盘、蓝牙电量与世界时钟 |

打开 [API 参考](docs/API.md) 查看字段和权限，在[开发指南](docs/DEVELOPMENT.md)中查看编辑器补全与[实时预览](tools/preview.py)的使用方法。使用扩展能力前请核对目标版本支持的字段。

## API 2 快速开始

1. 复制一个 `examples/` 下的样例目录
2. 修改 `manifest.json` 和 `face.json`
3. 保持 `id` 不变时递增 `version`
4. 在 Vitro 的小组件管理中导入目录
5. 打开小组件库预览每个声明的尺寸，再拖到桌面验证

API 2 组件包不包含脚本、动态库、常驻进程或外部网络请求。

## 兼容范围

- 声明式组件使用 API 2，独立进程组件使用 API 3
- 包格式：manifestVersion 1
- 平台：Vitro Desktop Windows x64 正式版
- 独立进程插件宿主：支持 API 3，区域与堆叠由宿主管理

## 许可证

样例和文档使用 AGPL-3.0-or-later。每位作者保留自己贡献内容的版权。AGPL 允许商业使用。需要限制商业使用时，请为自己的组件提供单独的专有许可或双重许可。Vitro Desktop 本体及其内部实现不属于本仓库授权范围。详见 `LICENSE-COMMERCIAL-NOTES.md`。
