<h1 align="center">NOVA on LUMIX DC-G100D</h1>

<h3 align="center">面向松下 LUMIX DC-G100D 的胶片模拟、实时 3D LUT、超采样 4:3 Open Gate 与录像时长解除</h3>

<p align="center">
  <a href="README.md">English</a> · <b>简体中文</b>
</p>

<p align="center">
  <img alt="Camera: DC-G100D (MC3231)" src="https://img.shields.io/badge/camera-DC--G100D%20(MC3231)-FEB518?style=flat-square">
  <img alt="Firmware: V1.5" src="https://img.shields.io/badge/firmware-V1.5-555?style=flat-square">
  <img alt="Status: Hardware Verified · Organizing Release" src="https://img.shields.io/badge/status-hardware%20verified%20%C2%B7%20organizing%20release-3fb950?style=flat-square">
  <img alt="Based on NOVA by frxncyyy" src="https://img.shields.io/badge/based%20on-NOVA%20by%20frxncyyy-blueviolet?style=flat-square">
  <img alt="Licence: MIT + Commons Clause (Not for Sale)" src="https://img.shields.io/badge/licence-MIT%20%2B%20Commons%20Clause-blue?style=flat-square">
</p>

---

> [!NOTE]
> **项目预告**  
> 本项目是开源相机增强固件 **[NOVA](https://github.com/frxncyyy/nova)** 在 **Panasonic LUMIX DC-G100D**（内部机型码 `MC3231`，官方固件 `Ver.1.5`）上的移植版本。  
> 目前**全部核心功能与 Flash 持久化冷启动引导均已在真机 DC-G100D V1.5 上实测跑通**。源码、技术文档、离线仿真工具与安全安装指南正在整理清洗中，很快将陆续开源发布。

> [!WARNING]
> **机型与安全提示**
> - 本项目**仅适用于 Panasonic LUMIX DC-G100D**（机型码 `MC3231`，`V1.5`），**切勿**尝试刷入 GX80 / GX85、GX9 或初代 G100（非 D 版）等其他机型。
> - 固件修改存在不可逆风险，请等待后续正式发布安装指南后再按说明操作，切勿随意刷写未验证文件。

---

## 实机已验证功能

- **SD 卡侧载 + 极简 Flash 持久化引导**  
  对齐 GX80 `loader_v6` 两步法思路：Flash 仅写入极小的 **92 字节 Stage-1 引导器**（挂在 SD 卷挂载路径），约 400 KiB 主程序 `G100DLDR.BIN` 完全留在 SD 卡根目录。拔电池冷启动与拨开关热重启均可自动拉起 NOVA；日常更新只需替换 SD 卡文件，无需再动 Flash。
- **实时 3D LUT 与胶片模拟架（Real-Time LUTs & Film Shelf）**  
  接入 G100D 硬件 3D LUT 管线，支持 NOVA 内置胶片模拟、自定义 `.cube` LUT、强度调节、影调曲线（Tone Tuner）与八色混色器（Color Mixer），取景与拍摄实时生效。
- **超采样 4:3 Open Gate 录像**  
  真机实测通过 **`3968×2976 → 3328×2496`（4:3 超采样 Open Gate，100 Mbps MP4 AAC，24p / 25p / 30p）**，画面无绿边、无拉伸失真，支持相机内与电脑原生流畅回放。
- **录像时长限制解除与视频增强**  
  解除原厂 4K 10 分钟 / 29:59 录像时长限制，支持高码率档位与同步扫描（Synchro Scan）。
- **完整中英双语界面与触控/按键交互**  
  适配 G100D 960×640 OSD，完整支持触控与实体按键操作，内置基于 **HarmonyOS Sans SC（鸿蒙黑体）** 精调的清晰中文点阵字模，支持中/英切换。
- **可靠性与防砖保护机制**  
  - `A:\NOVA.RUN` 防崩溃循环熔断（异常重启自动跳过加载）
  - 1.5 秒心跳看门狗（后台任务异常时所有按键/触控/显示钩子自动透传原厂）
  - `NOVA.CFG` / `NOVA.NEW` 自动配置持久化与严格 FNV-1a 完整性校验
  - 基于 **Unicorn Cortex-A7** 的离线全链路冷/热启动与故障注入仿真测试套件

---

## 即将发布的内容

- [ ] 整理并开源 G100D 移植层源码、编译脚本与 PC 模拟器
- [ ] 发布纯 RAM 体验包（零 Flash 写入，随时拔电池还原）
- [ ] 发布离线 Unicorn Cortex-A7 仿真校验工具与逆向技术文档
- [ ] 发布完整的双步持久化安装工具、原厂退回包生成脚本与中英文图文教程

---

## 致谢与参考来源

本项目的实现离不开以下优秀开源项目与社区研究者的奠基性工作，谨致以诚挚感谢：

- **[NOVA (frxncyyy/nova)](https://github.com/frxncyyy/nova)** — by **[@frxncyyy](https://github.com/frxncyyy)**  
  本项目最核心的上游来源。NOVA 的完整 UI 框架、胶片架、3D LUT / 影调 / 混色器引擎、Open Gate 实现思路、`loader_v6` 两步持久化架构、`NOVA.RUN` 防崩溃循环与心跳看门狗机制均源自 NOVA 原项目。
- **[NOVAX9 (hoangphi01/novax9)](https://github.com/hoangphi01/novax9)** — by **[@hoangphi01](https://github.com/hoangphi01)**  
  为 LUMIX GX9 移植 NOVA 的先行探索，在跨机型移植经验、分阶段安全发布策略与实机避坑方面提供了宝贵参考。
- **[LumiMod / Luminol](https://github.com/LumiMod/Luminol)** & **[LumiMod / LumixTool](https://github.com/LumiMod/LumixTool)**  
  松下 LUMIX 固件容器解析、加解密与底层逆向工具链的重要开源社区基础。
- **[open-camera-firmware](https://github.com/iampaulc/open-camera-firmware)** — by **[@iampaulc](https://github.com/iampaulc)**  
  开放相机固件逆向与研究方法论的重要参考。
- **HarmonyOS Sans SC（鸿蒙黑体）**  
  用于生成本项目相机端小屏高清晰度中文字模。

---

## 开源协议

遵循上游 NOVA 项目协议，采用 **MIT + Commons Clause（严禁商业销售 / Not for Sale）**。  
个人免费学习、使用与二次开发欢迎交流，禁止任何形式的商业打包售卖或有偿代刷。

本项目与松下公司（Panasonic Corporation）无任何关联。
