# Vitro Widgets

公开的小组件开发文档与免费样例。

本仓库面向 Vitro Widgets API 2。组件使用声明式 `manifest.json` 和 `face.json`，由 Vitro Core 负责校验、渲染、布局、实例配置和生命周期管理。

## 仓库内容

- `docs/API.md`：API 2 清单、数据格式、尺寸和能力说明
- `docs/DEVELOPMENT.md`：本地验证、调试和发布建议
- `examples/`：可直接导入的免费样例
- `.github/`：Issue 表单、Pull Request 模板和贡献规范

## 快速开始

1. 复制一个 `examples/` 下的样例目录
2. 修改 `manifest.json` 和 `face.json`
3. 保持 `id` 不变时递增 `version`
4. 在 Vitro 的小组件管理中导入目录
5. 打开小组件库预览每个声明的尺寸，再拖到桌面验证

组件包不包含脚本、动态库、常驻进程或外部网络请求。

## 兼容范围

- API：2
- 包格式：manifestVersion 1
- 平台：Vitro Desktop 开发版
- 独立进程插件宿主：暂未开放

## 许可证`r`n`r`n样例和文档使用 AGPL-3.0-or-later。每位作者保留自己贡献内容的版权。AGPL 允许商业使用。需要限制商业使用时，请为自己的组件提供单独的专有许可或双重许可。Vitro Desktop 本体及其内部实现不属于本仓库授权范围。详见 `LICENSE-COMMERCIAL-NOTES.md`。

