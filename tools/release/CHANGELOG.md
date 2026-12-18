# Changelog

**English** · [简体中文](#zh-cn)


## v0.908 Preview — release candidate packaging (2026-12-19)

### Installer and distribution

- Follow upstream NOVA's repository layout: one polished root landing README, user guidance under `docs/`, source,
  simulator and technical documentation under `developer/`, and changelog/release checklist under `tools/release/`.
- Add `installer/g100d_installer.py` with two routes: temporary RAM and persistent Flash.
- RAM: V1.5 version-word/mount/cave preflight, at most 20 halfwords per 90-second-settled USB session, four-session
  resume with read-back, and idempotent hook restoration.
- Flash: stage verified `key`, `loader` and `restore` containers plus app on SD; `flash-key` stages public verification
  material in RAM only. Camera updater performs all Flash writes.
- Bundle reproducible v0.908 core application and optional 326-LUT resource pack with manifests and checksums.
- Add 16 offline installer tests. No private signing scalar, key backup or firmware content key is shipped.
- Make every Markdown document bilingual, with complete English and Simplified Chinese sections.

### Verification status

- The v0.908 application and its implemented functions—including the full Video set—are tested and accepted on the
  G100D by the project maintainer.
- ARM rebuild, PC simulator regression/smoke, installer tests and static signed-container checks also pass offline.
- The new unified host installer commands and packaged Flash update sequence still require hardware acceptance as
  this exact release package.

## v0.908 Preview

- Improved English/Chinese layouts, film details and loading prompts; Live LUT list wraps first-to-last and back.
- Five-level battery reading beside the icon.
- Contextual DISP preview by page/current option; Synchro Scan frequency is peekable only when enabled.

## v0.907 Preview

- Moved native JPEG grain into Fine-tune, following NOVA's arrangement/interaction; removed diagnostic counters.

---

<a id="zh-cn"></a>
# 变更日志

## v0.908 Preview — 发布候选版打包（2026-12-19）

### 安装器与分发

- 遵循上游 NOVA 的仓库布局：根目录设一个完善的项目落地 README，用户指南位于 `docs/`，源代码、模拟器和技术文档位于 `developer/`，变更日志/发布清单位于 `tools/release/`。
- 新增 `installer/g100d_installer.py`，提供两条路线：临时 RAM 与持久化 Flash。
- RAM：进行 V1.5 版本字/挂载/cave 预检，每个稳定 90 秒的 USB 会话最多处理 20 个半字，支持带读回验证的四会话续接，并以幂等方式恢复钩子。
- Flash：将已验证的 `key`、`loader` 和 `restore` 容器以及应用程序暂存到 SD 卡；`flash-key` 仅将公开验证材料暂存到 RAM。所有 Flash 写入均由相机更新程序执行。
- 捆绑可复现的 v0.908 核心应用程序以及可选的、包含 326 个 LUT 的资源包，并附带清单与校验和。
- 新增 16 项离线安装器测试。发布包不包含任何私有签名标量、密钥备份或固件内容密钥。
- 全部 Markdown 文档均提供完整的英文与简体中文内容。

### 验证状态

- v0.908 应用程序及其已实现的全部功能（包括完整的 Video 功能集）已在 G100D 上由项目维护者完成实机测试并验收通过。
- ARM 重新构建、PC 模拟器回归/冒烟测试、安装器测试以及对签名容器的静态检查也均在离线环境下通过。
- 新的统一主机安装器命令与封装 Flash 更新流程仍需作为这一确切发布包完成实机验收。

## v0.908 Preview

- 改进英文/中文布局、胶片详情和加载提示；Live LUT 列表可在首尾之间循环切换。
- 在电池图标旁显示五级电量读数。
- 按页面/当前选项显示相应的 DISP 预览；仅当 Synchro Scan 已启用时，才可查看其频率。

## v0.907 Preview

- 参照 NOVA 的布局/交互方式，将原生 JPEG 颗粒移入 Fine-tune；移除诊断计数器。
