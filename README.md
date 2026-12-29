# Vitro Widgets

公开的小组件开发文档与免费样例。

开发可交互的独立进程组件，请从 [API 3 交互画布开发指南](docs/API3.md) 开始。配套开发版提供[坐标板示例](process-examples/canvas-pad)、[C++ SDK](sdk/canvas.hpp) 和 [进程清单 Schema](schemas/process-manifest.schema.json)。只需公开资料和开发版即可接入。

下列示例面向 Vitro Widgets API 2。组件使用声明式 `manifest.json` 和 `face.json`，由 Vitro Core 负责校验、渲染、布局、实例配置和生命周期管理。

## 仓库内容

- `docs/API3.md`：API 3 独立进程交互画布开发手册、线协议、开放数据与右键菜单
- `sdk/canvas.hpp`：API 3 单头文件 C++ SDK
- `schemas/`：API 2 清单/布局 Schema 与 API 3 进程清单 Schema
- `process-examples/`：API 3 独立进程画布示例（[坐标板](process-examples/canvas-pad)）
- `docs/API.md`：API 2 清单、数据格式、尺寸和能力说明
- `docs/DEVELOPMENT.md`：本地验证、调试和发布建议
- `examples/`：可直接导入的 API 2 免费样例
- `.github/`：Issue 表单、Pull Request 模板和贡献规范

## 选择一个样例

| 样例 | 可以验证的功能 |
| --- | --- |
| [系统一览](examples/vitro-system-card) | 横竖布局、本地 PNG、音量与实例开关 |
| [今日目标](examples/vitro-daily-goal) | 五种配置、圆环、渐变、条件与按钮 |
| [随身仪表](examples/vitro-glance) | 天气、网络、磁盘、蓝牙电量与世界时钟 |

打开 [API 参考](docs/API.md) 查看字段和权限，在[开发指南](docs/DEVELOPMENT.md)中查看编辑器补全与[实时预览](tools/preview.py)的使用方法。扩展能力需要配套的 API 2 开发构建。

## 快速开始

1. 复制一个 `examples/` 下的样例目录
2. 修改 `manifest.json` 和 `face.json`
3. 保持 `id` 不变时递增 `version`
4. 在 Vitro 的小组件管理中导入目录
5. 打开小组件库预览每个声明的尺寸，再拖到桌面验证

组件包不包含脚本、动态库、常驻进程或外部网络请求。

## 兼容范围

- 声明式组件使用 API 2，独立进程组件使用 API 3
- 包格式：manifestVersion 1
- 平台：Vitro Desktop 开发版
- 独立进程插件宿主：开发版 API 3 已开放，区域与堆叠由宿主管理

## 许可证

样例和文档使用 AGPL-3.0-or-later。每位作者保留自己贡献内容的版权。AGPL 允许商业使用。需要限制商业使用时，请为自己的组件提供单独的专有许可或双重许可。Vitro Desktop 本体及其内部实现不属于本仓库授权范围。详见 `LICENSE-COMMERCIAL-NOTES.md`。
