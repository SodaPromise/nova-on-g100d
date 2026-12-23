# NOVA G100D — validation record and installer acceptance plan

**English** · [简体中文](#zh-cn)


[Developers](DEVELOPERS.md) · [Installer](INSTALLER.md) · [User installation guide](../docs/installation-first-time.md) · [Feedback](../README.md#feedback-and-bug-reports)

This page records what is confirmed for V0.912 and what remains for the new host installer and packaged Flash update
sequence. It distinguishes maintainer-confirmed camera results from offline verification of the repository package.

Target: Panasonic DC-G100D / MC3231 / stock V1.5.

## 1. V0.912 application — hardware-confirmed

The project maintainer has tested and accepted the V0.912 application on hardware, including:

- Setup, bilingual interface, touch and hardware keys, timing and responsiveness.
- Film shelf and Look library, film strength and variants, Film WB/manual WB, Tone tuner and eight-band Colour mixer.
- Live LUT including preview/apply, optional 326-record pack, built-in entries, card formats and list wrap.
- Native JPEG grain at its implemented levels, including the V0.912 Fine-tune placement and saving/activation path.
- Still capture, JPEG output and in-camera playback with these features.
- Overlays/frame guides, safe areas and frame-outside dimming.
- Automatic `NOVA.CFG`/`NOVA.NEW` save and restore, reset, About counts and normal shutdown/return to stock view.
- **Every implemented Video feature**: recording-limit removal; FHD 50/100 Mbps; 4K 125/150 Mbps; 4:3 Open Gate
  at 3328×2496 MP4/AAC; Synchro Scan and Frequency 24.0–1000.0 Hz in 0.1 Hz steps, including in-camera playback.

The application build is reproducible: 276,208 B, SHA-256
`5cf8e0b07c9e115e9988388b49d44da5892cedfbde199ada556c7535da135848`.

## 2. Offline package verification (2026-12-19)

| Check | Method | Result / boundary |
|---|---|---|
| Public ARM build | Isolated copy, ARM GNU Toolchain 10.2.1, read-only upstream input, Pillow/font present | **PASS.** BIN hash above; six trampolines, `.far/.bss` bounds and `g_state == __bss_start` checks pass |
| Windows simulator regression | MinGW-w64 8.1 test DLL with `dist/.../NOVALUTS.BIN` and local `TEALORNG.CUB` fixture | **PASS.** LUT/resource pack, config persistence/retry, input/interface, grain, frames, video tables and guards |
| Simulator smoke | No-pack build and `sim_v9_app.py --smoke` | **PASS.** Four 960×640 screenshots generated |
| Installer tests | `python -B installer/tests/test_installer.py` | **PASS 17/17.** RAM sessions/refusals/restore, public-key staging/count, real asset hashes, atomic card staging and cleanup |
| Flash containers | Independent static parsing/decryption/signature checks | **PASS.** 37 components decode/hash-verify; 64/192/0 B `program` diffs; valid project signatures (cross-checked with `cryptography`) |
| Unicorn model | Development ARMv7-A script on current app + signed loader package | **PASS 12/12 modelled branches.** Firmware file/RTOS/display APIs are stubbed; this supplements camera results, not replaces them |

Re-run from repository root:

```powershell
$env:PYTHONDONTWRITEBYTECODE='1'
python -B installer/tests/test_installer.py
```

The full PC regression uses a separate `TEALORNG.CUB` fixture not required for installation; commands are in
[DEVELOPERS.md](DEVELOPERS.md#6-tests).

### 2.1 Installer safety state machine covered offline

- **RAM:** four sessions `20+20+20+2` halfwords, read-back each batch, maximum 25 commands for a full batch. Wrong
  version word, dirty/unknown cave data, unknown or inconsistent hook and unknown verifier key stop before writes.
  Hook restore is idempotent. Native writes are limited to the 62 planned halfword addresses plus the two hook
  halfwords.
- **Public-key staging:** checks both V1.5 version halfwords and accepts only the official Panasonic key or already
  staged project key; at most two resumable 16+16 halfword sessions (<=20 commands/session) including 32 writes and two block reads. Unknown state is refused before any
  write.
- **Card staging:** requires a camera-style root with `DCIM`; refuses stale `NOVA.RUN` or root `.upd` files where
  applicable; writes each target as sibling `.novatmp`, fsyncs, hashes it, atomically replaces target, hashes target
  again and cleans temp files.

## 3. Installer acceptance — Route A, Temporary RAM (R2)

The V0.912 app and its features are already accepted. This table checks only the **new public host flow** that installs
the RAM bootstrap. Owner approval is required for physical operations on the camera.

| # | Check | Expected / pass criterion | Status |
|---:|---|---|---|
| A1 | Camera menus confirm DC-G100D V1.5; Fn4 assigned to `AF/AE LOCK`; charged battery; DCIM card | Supported starting state | Pending |
| A2 | `ram-card --sd E:\` to a real camera card | Copies core and optional pack atomically; hashes match; preserves CFG | Offline tested |
| A3 | Power OFF, hold Fn4(AF/AE LOCK)+WB+DISP, enter engineering mode, connect USB and bind WinUSB; `ram --status` | `04DA:2370` found; version anchors pass; stock hook; `0/62`; no writes | Pending |
| A4 | Run `ram`, allow 90 s settle, session 1 | Read-back `20/62`, remaining 42; no error | Pending (mocked only) |
| A5 | Power-switch OFF→ON without removing battery, re-enter mode, session 2 | Resumes to `40/62` | Pending (mocked only) |
| A6 | Repeat sessions 3 and 4 | `60/62`, then `62/62`; final session writes/verifies hook `28f2fdf6` | Pending (mocked only) |
| A7 | Unplug USB, power-switch OFF→ON without removing battery | App starts, configured long press opens menu; exit returns stock view | Pending host flow |
| A8 | Fully power down by removing battery, reinsert, boot stock; reinstall RAM route | Temporary code gone; stock works; rerun reaches installed; `NOVA.CFG` retained | Pending host flow |
| A9 | Absent/wrong-prefix/truncated `G100DLDR.BIN`, empty card, removed card | Loader returns stock path; stock camera works; no NOVA menu | Pending host flow |
| A10 | `ram --restore-hook` before reboot; second call | Original hook restored/read back; idempotent; reboot does not load NOVA | Pending real driver |
| A11 | Controlled interruption of a RAM batch/hook write | Next session resumes partial Stage-1; removing battery clears partial hook; fresh installation works | Pending optional |

Route A can be marked fully hardware-accepted once A1–A10 are recorded for this public host implementation.

## 4. Installer acceptance — Route B, Persistent Flash (R3)

Separate explicit approval per physical write. Use only candidate manifest packages and a full battery. Check normal
camera health before each write. Stop at the first abnormal update; do not interrupt an update deliberately.

| # | Check | Expected / pass criterion | Status |
|---:|---|---|---|
| B1 | Stock V1.5 baseline and working official updater; `flash-card --step key --sd E:\` | Only verified key package/app assets copied atomically; hashes match | Offline tested |
| B2 | Fn4 assigned AF/AE LOCK; service mode; `flash-key` after 90 s | V1.5 words pass; stock Panasonic key detected; 32 writes; project key read back; no Flash yet | Pending real driver |
| B3 | Unplug USB without power loss; press PLAYBACK; confirm camera update | Completes signed container header 1.51; restarts normally; stock photo/playback works; displayed firmware expected to stay stock V1.5 (program stamps unchanged)—record actual display | **Pending; writes Flash** |
| B4 | `flash-card --step loader --sd E:\` on same card | Loader header 1.52 + verified app/optional pack staged; hashes match | Offline tested |
| B5 | Insert card, boot normally, press PLAYBACK, confirm update | Completes signed container header 1.52; restarts; loader starts verified NOVA app; displayed firmware expected to stay stock V1.5—record actual | **Pending; writes Flash** |
| B6 | Remove battery fully >=10 s, reinsert, boot with valid card | Flash loader persists; app loads again; settings/card remain | Pending |
| B7 | Move `G100DLDR.BIN` off card or remove card; boot | Stock path works; no NOVA menu | Pending |
| B8 | Controlled invalid app (wrong magic/short file) on card | Loader returns to stock path; stock camera usable | Pending |
| B9 | Move root app away; `flash-card --step restore --sd E:\` | Copies only recovery header 1.53; refuses app/legacy `.upd` present | Offline tested |
| B10 | Boot recovery card, press PLAYBACK, confirm, restart | Writes official component payloads back; Panasonic key restored; project loader gone; camera normal; display remains stock level | **Pending; writes Flash; R3 risk** |
| B11 | After restore, normal card/no app; old project-signed update no longer accepted; repeat B2 | No hidden trust; reinstall from RAM staging works | Pending |
| B12 | Verify actual displayed firmware after B3/B5/B10 | Record observed value; expected stock V1.5 because package header versions do not alter program stamps | Pending |

Before release notes claim persistent Flash fully verified, record B2–B12 outcomes on the target camera.

## 5. Reporting guide

Use the [camera-test template](../.github/ISSUE_TEMPLATE/camera-test.md), open a
[GitHub issue](https://github.com/SodaPromise/nova-on-g100d/issues), or email **sodaxunuo@gmail.com**.

```text
Camera / model MC3231 / firmware:
Route and exact step (RAM session progress or Flash header version):
NOVA / optional-pack / Flash package versions or release names (when relevant):
Host OS/Python/PyUSB/libusb version; battery / SD model / filesystem:
Root file names and sizes (no private photos/config secrets):
Expected behavior:
Actual behavior / exact screen or installer text:
Repeat count; full power removal clears? stock no-card boot works?
Artifacts (screenshot, short clip, redacted log):
```

Never send private signing material, key backups, decrypted firmware or an unreviewed full-card image.

---

<a id="zh-cn"></a>
# NOVA G100D — 验证记录与安装器验收计划

[开发者](DEVELOPERS.md) · [安装器](INSTALLER.md) · [用户安装指南](../docs/installation-first-time.md) · [反馈](../README.md#feedback-and-bug-reports)

本页记录 V0.912 已确认的内容，并说明仅新统一主机安装器与封装 Flash 更新序列仍待验收。页面区分维护者已在相机实机上确认的结果，与对仓库包的离线验证。

目标：Panasonic DC-G100D / MC3231 / 原厂 V1.5。

## 1. V0.912 应用——已通过实机确认

项目维护者已在实机上测试并验收 V0.912 应用，包括：

- 设置、双语界面、触摸与硬件按键、时序与响应性。
- 胶片货架与 Look 库、胶片强度与变体、胶片白平衡/手动白平衡、色调调校器与八段色彩混合器。
- Live LUT，包括预览/应用、可选的 326 条记录包、内置条目、卡上格式与列表循环。
- 已实现各级别的原生 JPEG 颗粒，包括 V0.912 的 Fine-tune 菜单位置及保存/激活路径。
- 使用这些功能进行静态照片拍摄、JPEG 输出与机内回放。
- 叠加层/构图框、安全区域与画幅外区域变暗。
- `NOVA.CFG`/`NOVA.NEW` 自动保存与恢复、重置、About 计数以及正常关机/返回原厂界面。
- **全部已实现的视频功能**：解除录制限制；FHD 50/100 Mbps；4K 125/150 Mbps；4:3 Open Gate
  以 3328×2496 MP4/AAC 输出；Synchro Scan 与 Frequency 24.0–1000.0 Hz（步进 0.1 Hz），包括机内回放。

该应用构建可复现：276,208 B，SHA-256
`5cf8e0b07c9e115e9988388b49d44da5892cedfbde199ada556c7535da135848`。

## 2. 离线包验证（2026-12-19）

| 检查项 | 方法 | 结果／边界 |
|---|---|---|
| 公开 ARM 构建 | 隔离副本，ARM GNU Toolchain 10.2.1，只读上游输入，存在 Pillow/字体 | **通过。** BIN 哈希如上；六个跳板、`.far/.bss` 边界以及 `g_state == __bss_start` 检查均通过 |
| Windows 模拟器回归测试 | 使用带 `dist/.../NOVALUTS.BIN` 与本地 `TEALORNG.CUB` 夹具的 MinGW-w64 8.1 测试 DLL | **通过。** LUT/资源包、配置持久化/重试、输入/界面、颗粒、画幅、视频表与保护检查 |
| 模拟器冒烟测试 | 无包构建与 `sim_v9_app.py --smoke` | **通过。** 生成四张 960×640 截图 |
| 安装器测试 | `python -B installer/tests/test_installer.py` | **通过 17/17。** RAM 会话/中止情形/恢复、公钥暂存/计数、真实资产哈希、卡上原子暂存与清理 |
| Flash 容器 | 独立静态解析/解密/签名检查 | **通过。** 37 个组件完成解码/哈希校验；`program` 差异为 64/192/0 B；项目签名有效（已用 `cryptography` 交叉核对） |
| Unicorn 模型 | 对当前应用与已签名加载器包运行开发用 ARMv7-A 脚本 | **通过 12/12 个建模分支。** 固件文件/RTOS/显示 API 为桩实现；这是对相机实测结果的补充，而非替代 |

从仓库根目录重新运行：

```powershell
$env:PYTHONDONTWRITEBYTECODE='1'
python -B installer/tests/test_installer.py
```

完整的 PC 回归测试使用单独的 `TEALORNG.CUB` 夹具，安装过程不需要该夹具；命令见
[DEVELOPERS.md](DEVELOPERS.md#6-tests)。

### 2.1 已离线覆盖的安装器安全状态机

- **RAM：** 四个会话共 `20+20+20+2` 个半字，每批均回读，完整批次最多 25 条命令。版本字错误、cave 数据为脏或未知、钩子未知或不一致以及验证器密钥未知时，均会在写入前停止。钩子恢复是幂等的。原生写入仅限计划内的 62 个半字地址以及两个钩子半字。
- **公钥暂存：** 检查两个 V1.5 版本半字，仅接受官方 Panasonic 密钥或已暂存的项目密钥；最多 两轮断点续传（16+16 半字，每轮 ≤20 条命令），其中包括 32 次写入和两次块读取。遇到未知状态时，会在任何写入前中止处理。
- **卡上暂存：** 要求卡根目录为相机式布局并包含 `DCIM`；在适用情况下，若存在过期的 `NOVA.RUN` 或根目录 `.upd` 文件，则中止操作；每个目标先写为同目录的 `.novatmp`，执行 fsync、计算哈希，再原子替换目标，随后再次对目标计算哈希并清理临时文件。

## 3. 安装器验收——路线 A：临时 RAM（R2）

V0.912 应用及其功能已通过验收。本表仅检查安装 RAM 引导程序的**新统一主机端安装流程**。在相机上执行物理操作需要设备所有者批准。

| # | 检查项 | 预期／通过标准 | 状态 |
|---:|---|---|---|
| A1 | 相机菜单确认 DC-G100D V1.5；Fn4 设为 `AF/AE LOCK`；电池电量充足；卡内有 DCIM | 受支持的起始状态 | 待验收 |
| A2 | 对真实相机卡运行 `ram-card --sd E:\` | 原子复制核心与可选包；哈希一致；保留 CFG | 已离线测试 |
| A3 | 关机，按住 Fn4(AF/AE LOCK)+WB+DISP 进入工程模式，连接 USB 并绑定 WinUSB；运行 `ram --status` | 找到 `04DA:2370`；版本锚点检查通过；原厂钩子；`0/62`；无写入 | 待验收 |
| A4 | 运行 `ram`，留出 90 s 稳定时间，会话 1 | 回读 `20/62`，剩余 42；无错误 | 待验收（仅经模拟） |
| A5 | 不取出电池，将电源开关从 OFF→ON，重新进入工程模式，会话 2 | 续传至 `40/62` | 待验收（仅经模拟） |
| A6 | 重复会话 3 和 4 | 达到 `60/62`，随后 `62/62`；最后一个会话写入/校验钩子 `28f2fdf6` | 待验收（仅经模拟） |
| A7 | 拔下 USB，不取出电池，将电源开关从 OFF→ON | 应用启动，配置为长按的操作可打开菜单；退出后返回原厂界面 | 待验收（主机端流程） |
| A8 | 取出电池以完全断电，装回电池，启动原厂系统；重新安装 RAM 路线 | 临时代码消失；原厂系统正常工作；重新运行可达到已安装状态；保留 `NOVA.CFG` | 待验收（主机端流程） |
| A9 | `G100DLDR.BIN` 缺失、前缀错误或截断，空卡，以及卡被取出 | 加载器回退到原厂路径；原厂相机功能正常；无 NOVA 菜单 | 待验收（主机端流程） |
| A10 | 重启前运行 `ram --restore-hook`；再次调用 | 原厂钩子恢复并回读确认；幂等；重启后不加载 NOVA | 待验收（真实驱动） |
| A11 | 受控中断一次 RAM 批次/钩子写入 | 下一会话续传未完成的 Stage-1；取出电池可清除不完整的钩子；全新安装正常工作 | 待验收（可选） |

在该公开主机端实现记录下 A1–A10 的结果后，路线 A 即可标记为完全通过硬件验收。

## 4. 安装器验收——路线 B：持久 Flash（R3）

每次物理写入均需单独明确批准。仅使用候选 manifest 所列的包，并确保电池电量充足。每次写入前检查相机是否正常。出现首次更新异常即停止；不要故意中断更新。

| # | 检查项 | 预期／通过标准 | 状态 |
|---:|---|---|---|
| B1 | 原厂 V1.5 基线，官方更新器工作正常；运行 `flash-card --step key --sd E:\` | 仅原子复制经校验的密钥包/应用资产；哈希一致 | 已离线测试 |
| B2 | Fn4 设为 AF/AE LOCK；服务模式；等待 90 s 后运行 `flash-key` | V1.5 版本字检查通过；检测到原厂 Panasonic 密钥；32 次写入；回读项目密钥；尚未写入 Flash | 待验收（真实驱动） |
| B3 | 在不掉电的情况下拔下 USB；按 PLAYBACK；确认相机更新 | 完成签名容器头为 1.51 的更新；正常重启；原厂拍照/回放正常；显示的固件版本预计仍为原厂 V1.5（program 标记未变）——记录实际显示值 | **待验收；写入 Flash** |
| B4 | 在同一张卡上运行 `flash-card --step loader --sd E:\` | 暂存加载器头 1.52 及经校验的应用/可选包；哈希一致 | 已离线测试 |
| B5 | 插入卡，正常启动，按 PLAYBACK，确认更新 | 完成签名容器头为 1.52 的更新；重启；加载器启动经校验的 NOVA 应用；显示的固件版本预计仍为原厂 V1.5——记录实际显示值 | **待验收；写入 Flash** |
| B6 | 取出电池至少 10 s 以完全断电，装回电池，使用有效卡启动 | Flash 加载器保持存在；应用再次加载；设置/卡仍保留 | 待验收 |
| B7 | 将 `G100DLDR.BIN` 移出卡，或取出卡；启动 | 原厂路径正常工作；无 NOVA 菜单 | 待验收 |
| B8 | 在卡上放置受控构造的无效应用（magic 错误/文件过短） | 加载器回退到原厂路径；原厂相机可正常使用 | 待验收 |
| B9 | 移走根目录下的应用；运行 `flash-card --step restore --sd E:\` | 仅复制恢复头 1.53；若存在应用或旧版 `.upd`，则中止操作 | 已离线测试 |
| B10 | 用恢复卡启动，按 PLAYBACK，确认，然后重启 | 写回官方组件数据载荷；恢复 Panasonic 密钥；项目加载器已移除；相机恢复正常；显示的固件版本仍为原厂级别 | **待验收；写入 Flash；R3 风险** |
| B11 | 恢复后，使用不含应用的普通卡；旧的项目签名更新不再被接受；重复 B2 | 无隐藏信任；从 RAM 暂存进行重新安装可正常工作 | 待验收 |
| B12 | 在 B3/B5/B10 后核实实际显示的固件版本 | 记录观测值；预计仍为原厂 V1.5，因为容器头版本并非显示版本，也不会改动 program 标记 | 待验收 |

在发布说明声称持久 Flash 已完全验证之前，需在目标相机上记录 B2–B12 的结果。

## 5. 报告指南

请使用[相机测试模板](../.github/ISSUE_TEMPLATE/camera-test.md)，提交 [GitHub issue](https://github.com/SodaPromise/nova-on-g100d/issues)，或发送邮件至 **sodaxunuo@gmail.com**。

```text
相机／型号 MC3231／固件：
路线及确切步骤（RAM 会话进度或 Flash 头版本）：
NOVA／可选资源包／Flash 包版本号或发布名称（如相关）：
主机操作系统／Python／PyUSB／libusb 版本；电池／SD 型号／文件系统：
根目录文件名及大小（不要包含私人照片／配置秘密）：
预期行为：
实际行为／确切的屏幕或安装器文本：
重复次数；完全取出电池能否清除？无卡原厂启动是否正常？
附件（截图、短视频、脱敏日志）：
```

切勿发送私人签名材料、密钥备份、解密后的固件或未经审查的整卡镜像。
