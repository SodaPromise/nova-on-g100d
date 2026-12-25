# Troubleshooting

**English** · [简体中文](#zh-cn)


[Home](../README.md) · [First-time installation](installation-first-time.md) · [Temporary RAM](ram-mode.md) · [Persistent Flash](flash-mode.md) · **Troubleshooting**

First separate the layer that failed:

| Layer | Typical evidence | Recovery boundary |
|---|---|---|
| Card application | Stock camera still reaches normal operation; NOVA menu hangs/crashes | Power down, remove NOVA card, boot stock. Flash/RAM loader state is separate. Check BIN hash/format. |
| Temporary RAM host session | `04DA:2370` missing, USB timeout, status reports stock hook after battery removal | Stock RAM returns with full power removal. Power-switch restart enters service mode again to resume. |
| Persistent loader / early stock boot | Camera fails even without the NOVA app/card, or update was interrupted | Changing cards does not undo Flash; no verified independent recovery method exists. Stop blind retries and follow the Flash boundary. |

## NOVA does not appear when I switch on

- **RAM route:** confirm `ram` reported installed and read-back verified. Unplug USB, keep the battery installed and use a
  power-switch OFF→ON, not a battery pull. Hold the configured entry key for about 550 ms (default `DISP.`). The prompt
  can be brief; judge by whether the menu opens. Check `ram --status`: after full power removal stock hook and `0/62`
  are expected; rerun `ram`.
- **Flash route:** confirm the second update actually completed and card root is `G100DLDR.BIN` with the verified hash.
  A missing/short/wrong-prefix file makes Stage-1 return to stock. Remove the card to confirm stock still works.
- **Both:** files must be at SD root, not inside an extracted folder. `NOVA.RUN` with `starting` makes the next start skip
  NOVA once and write `skipped`; move the marker away after backing it up if diagnosing a clean start.
- Inspect the card on a PC and compare SHA-256 with [`dist/SHA256SUMS.txt`](../dist/SHA256SUMS.txt) or
  [`installer/flash_manifest.json`](../installer/flash_manifest.json).

## The installer cannot find my camera (`04DA:2370`)

1. Confirm Fn4 is assigned to **AF/AE LOCK** in the camera button settings, then enter **temporary service mode**:
   OFF, hold **Fn4 + WB + DISP**, power ON, release when engineering screen appears. Normal photo mode normally exposes
   `04DA:2372` mass storage, not the installer interface.
2. Use a data-capable cable and direct USB port. Close Panasonic transfer/LUMIX Tether applications.
3. Windows: run Zadig → Options → List All Devices → choose ID `04DA 2370` → WinUSB. Only this interface. If the camera
   is not in service mode, the device appears under a different ID/mode.
4. Confirm Python requirements from repo root: `python -m pip install -r installer/requirements.txt`. The service module
   loads lazily; `--help` and card preparation do not open a device.

## The installer reports version anchor, mount point, cave or key mismatch

- `firmware anchor ... expected 5001`: the two V1.5 halfwords did not match. Nothing was written. Supported target is
  stock DC-G100D / MC3231 / V1.5 only. Remove the battery to clear any prior temporary RAM state and retry; if it
  still fails, stop and record the message.
- `mount point ... neither stock nor this tool's patch`: the RAM call is unknown or partially written. Removing the
  battery clears temporary state. Do not try to overwrite an unknown hook.
- `non-blank unknown cave word`: a planned RAM location contained neither `FFFF` nor this tool's exact target. No bytes
  were written. Clear RAM fully and start from documented stock state.
- `verifier key ... neither official V1.5 nor project`: `flash-key` refused before writing. Clear RAM and retry only on
  stock V1.5.
- `SD root has old NOVA.RUN` / `old MC3231e.upd` / `restore requires moving G100DLDR.BIN`: follow the prompt and move
  the named file to a backup location. Do not bypass by renaming only one of several update files.

## A RAM installer USB session stopped early

This is expected to be recoverable. A power-switch restart retains already-written RAM; removing the battery
does not. Keep the battery installed, power-switch OFF→ON, hold **Fn4 (assigned to AF/AE LOCK) + WB + DISP** to re-enter
service mode and rerun `python -B installer/g100d_installer.py ram`. Partial halfwords are accepted only as `FFFF` or
exact targets.
Allow the full 90-second settle period each time; do not rapidly reconnect to beat it.

If power was lost or the battery was removed in the middle of the final hook write, the hook may be partial and the next boot may
hang. Remove the battery again to clear all RAM, then restart the install from stock. No Flash was changed.

## Camera hangs after a RAM install or during use

If stock boot still works without the NOVA card, treat it as an application failure: power down, remove NOVA card,
start stock, copy the card files to PC and verify hash. A repeatable hang with the correct hash is a reportable bug;
avoid repeated hot-plugging. If the camera fails even with no card after a persistent Flash install/update, see below.

## A Flash update was rejected or interrupted

- During the first `key` update the RAM public key replacement is volatile. If update is rejected, let the camera
  power-cycle; stock RAM reloads the Panasonic key. Verify starting version is V1.5 and the card root has only the
  verified `key/G100DV15.bin` prepared by `flash-card --step key`.
- After the first update succeeds the camera should restart and work normally, but its displayed firmware version is
  expected to stay at the stock V1.5 level. The 1.51 value is only the signed container header; the program version
  stamps are unchanged. For the second update, prepare the `loader` card from the `loader/G100DV15.bin` container
  (header 1.52) and confirm the on-camera prompt. A rejected second update with stock operation still available is a
  stop-and-diagnose condition: check the previous update succeeded, package hash and card root.
- **If update is interrupted, the loader hangs early, or the camera will not boot normally:** removing the card cannot
  undo Flash. Do not repeatedly power-cycle or retry blindly. The project has no verified independent recovery method.
  The restore `1.53` container is usable only if the camera still reaches the official updater. This is the R3 worst
  case described in [Persistent Flash](flash-mode.md#failure-boundaries).

## NOVA settings look reset or old values return

Settings are stored as `NOVA.CFG` with `NOVA.NEW` as the previous verified fallback. The app first writes NEW, checks
length/read-back, then writes CFG; valid v2 content must match its `#fnv=` integrity value. Both damaged or missing ->
defaults. Power loss during save can lose the newest change; the fallback is intentional. Old headless text files are
not loaded. Preserve both files when updating. Reset from the NOVA UI writes defaults back after leaving the menu.

## My own LUT is not listed or looks wrong

- On camera use document-supported card paths/formats: `.CUB` files need 8.3 short names under `LUTS`, or `.GX3` files.
  Long `.cube` names are not guaranteed by the camera FAT driver.
- Confirm the file is readable, non-empty and a supported cube size. 17³ and 33³ convert; 65³ needs 53,736 bytes while
  the current camera work area is 34,560 bytes, so it is rejected. 6-bit LUT nodes are output tables, not sensor bit
  depth; they do not promise 14-bit capture.
- The simulator converts on the host and can preview through `NOVA_LUT_PACK`. That does not prove a given CUBE will
  parse in-camera. Report the exact file size/format and whether the simulator accepts it.
- Check base settings: camera-style vs V-Log L input changes the look. Film WB and colour mixer also layer before or with
  the final table. Live LUT opacity starts at 100% each session and is not persisted.

## Battery percentage jumps between values

It is designed that way in this preview. The UI shows five stock levels: 100, 75, 50, 20 and 5. The simulator fixes
75%. Offline investigation did not establish a continuous remaining-charge source usable from the stock interfaces;
values without percentage meaning are not rendered as numeric bars.

## Video mode fails, recording stops, or output has artifacts

Record the exact mode (Open Gate/aspect, rate, codec, resolution, bitrate), card model, duration, whether the camera was
recording when changed, and whether the clip plays in camera and on PC. Restore stock video settings and retry a normal
mode to isolate the option. Use a fast known-good card for high bitrate. After toggling Open Gate, switch through
playback once or half-press the shutter to reinitialize the pipeline. The V0.913 video functions are hardware-accepted;
a reproducible failure with a known-good card is useful bug-report information.

## Synchro Scan frequency cannot be adjusted or no flicker change appears

Confirm you are in a supported video exposure mode, recording is stopped and the Synchro Scan toggle is on. V0.913 only
exposes the frequency item for edit/peek when enabled; toggling during recording is rejected. Try the measured light or
screen frequency in 0.1 Hz steps and check whether the banding pattern moves or disappears; include the light type,
frequency setting and a short clip in a report.

## Version anchor mismatch (`0x0151` instead of `0x0150`)

Newer factory batches of the DC-G100D can ship with a newer minor firmware revision (`0x0151` / V1.51) pre-installed
even if the menu shows `1.5`. The installer intentionally stops before writing anything because firmware offsets, hooks
and verifier keys can shift across minor revisions. **Do not modify the script to bypass the version check and do not
attempt to force-flash V1.50 packages onto a `0x0151` body.** Stock Panasonic updaters also refuse downgrades. Support
for `0x0151` requires dedicated offset verification first.

## `flash-card` fails with a Git LFS pointer error

If you downloaded the repository using GitHub's **Download ZIP** (or cloned without Git LFS), the three files under
`installer/flash_assets/` are 130-byte LFS pointer placeholders instead of the 100.5 MiB firmware containers. Download
**`flash-assets-v1.5.zip`** from the **GitHub Release attachments** and extract it into the repository root, then run
`flash-card` again.

## NOVA is in the wrong menu language

The default in this preview is Simplified Chinese for a clean config. Open Interface settings and select English or
Chinese. Delete or reset an old `NOVA.CFG` only after backing it up; old non-v2 formats fall back to defaults. The
simulator changes language with **L** or the language picker; that hotkey is not a camera control.

## Still stuck?

Open an issue with:

- Camera: `DC-G100D / MC3231`, firmware version shown by camera, and whether any earlier prototype/patch was installed.
- Route and exact step: `ram-card`, RAM session number/progress, `flash-card step`, `flash-key`, first/second/restore
  camera update, or normal post-install use.
- NOVA and Flash package versions or release names, when relevant.
- SD root file list and filesystem; remove personal photos and personal LUT contents from any excerpt.
- Exact installer output/screen message, what you expected, what happened, and whether it repeats after a clean restart.
- For UI/video issues: page/option, entry key, photo or short recording if safe to share.

You can also contact the maintainer at **[sodaxunuo@gmail.com](mailto:sodaxunuo@gmail.com)** or open a
[GitHub issue](https://github.com/SodaPromise/nova-on-g100d/issues). Never upload private signing keys, key backups,
decrypted official firmware, or an unredacted full-card image. Installer acceptance fields are also listed in
[`developer/TESTPLAN.md`](../developer/TESTPLAN.md).

---

<a id="zh-cn"></a>
# 故障排查

[首页](../README.md) · [首次安装](installation-first-time.md) · [临时 RAM](ram-mode.md) · [持久化 Flash](flash-mode.md) · **故障排查**

首先区分发生故障的层级：

| 层级 | 典型证据 | 恢复边界 |
|---|---|---|
| 存储卡上的应用 | 原厂相机仍可正常操作；NOVA 菜单挂起/崩溃 | 关机，取出 NOVA 存储卡，启动原厂系统。Flash/RAM 加载器状态是独立的。检查 BIN 哈希/格式。 |
| 临时 RAM 主机端会话 | 取出电池后 `04DA:2370` 缺失、USB 超时，或状态报告原厂钩子 | 完全断电会恢复原厂 RAM 状态。用电源开关重启会再次进入服务模式以继续。 |
| 持久化加载器 / 原厂启动早期 | 即使没有 NOVA 应用/存储卡，相机仍启动失败，或更新被中断 | 更换存储卡不会撤销 Flash；不存在经过验证的独立恢复方法。停止盲目重试，并遵循 Flash 的失效边界。 |

## 打开相机后 NOVA 未出现

- **RAM 路径：** 确认 `ram` 报告已安装且回读校验通过。拔下 USB，保持电池安装，并使用电源开关从 OFF→ON，而不是拔出电池。按住配置的进入键约 550 ms（默认 `DISP.`）。提示可能很短；以菜单是否打开作为判断依据。检查 `ram --status`：完全断电后，预期显示原厂钩子与 `0/62`；随后重新运行 `ram`。
- **Flash 路径：** 确认第二次更新确实已完成，并且存储卡根目录中是具有已验证哈希的 `G100DLDR.BIN`。文件缺失、过短或前缀错误会使 Stage-1 返回原厂状态。取出存储卡以确认原厂系统仍能工作。
- **两条路径均适用：** 文件必须位于 SD 卡根目录，而不是解压出的文件夹内。带有 `starting` 的 `NOVA.RUN` 会让下一次启动跳过 NOVA 一次并写入 `skipped`；如果正在诊断一次干净启动，请先备份该标记文件，再将其移走。
- 在 PC 上检查存储卡，并将 SHA-256 与 [`dist/SHA256SUMS.txt`](../dist/SHA256SUMS.txt) 或 [`installer/flash_manifest.json`](../installer/flash_manifest.json) 比较。

## 安装器找不到我的相机（`04DA:2370`）

1. 确认相机按钮设置中已将 Fn4 指定为 **AF/AE LOCK**，然后进入 **临时服务模式**：按 OFF，按住 **Fn4 + WB + DISP**，再开机，出现工程屏幕时松开。普通拍照模式通常提供的是 `04DA:2372` 大容量存储，而不是安装器接口。
2. 使用支持数据传输的线缆，并直接连接 USB 端口。关闭 Panasonic 传输/LUMIX Tether 应用程序。
3. Windows：运行 Zadig → Options → List All Devices → 选择 ID `04DA 2370` → WinUSB。仅针对此接口。如果相机不在服务模式，设备会以不同的 ID/模式出现。
4. 在仓库根目录确认 Python 依赖：`python -m pip install -r installer/requirements.txt`。服务模块按需延迟加载；`--help` 和准备存储卡都不会打开设备。

## 安装器报告版本锚点、挂载点、cave 或密钥不匹配

- `firmware anchor ... expected 5001`：两个 V1.5 半字不匹配。未写入任何内容。受支持的目标仅为原厂 DC-G100D / MC3231 / V1.5。取出电池以清除任何先前的临时 RAM 状态并重试；如果仍然失败，请停止并记录该消息。
- `mount point ... neither stock nor this tool's patch`：该 RAM 调用值为未知，或只写入了一部分。取出电池会清除临时状态。不要尝试覆盖未知钩子。
- `non-blank unknown cave word`：计划使用的 RAM 位置既不是 `FFFF`，也不是本工具的确切目标值。未写入任何字节。完全清除 RAM，并从文档说明的原厂状态开始。
- `verifier key ... neither official V1.5 nor project`：`flash-key` 在写入前即被拦下。清除 RAM，并仅在原厂 V1.5 上重试。
- `SD root has old NOVA.RUN` / `old MC3231e.upd` / `restore requires moving G100DLDR.BIN`：遵循提示，将所指文件移到备份位置。不要通过只重命名多个更新文件中的一个来绕过此要求。

## RAM 安装器的 USB 会话提前停止

这属于预期内可恢复的情况。用电源开关重启会保留已写入的 RAM；取出电池会将其清除。保持电池安装，用电源开关从 OFF→ON，按住 **Fn4（已指定为 AF/AE LOCK）+ WB + DISP** 以重新进入服务模式，并重新运行 `python -B installer/g100d_installer.py ram`。部分半字仅按 `FFFF` 或确切目标值接受。
每次都要留足完整的 90 秒稳定等待时间；不要为了抢时间而快速重连。

如果在最终钩子写入过程中断电或取出了电池，钩子可能处于部分写入状态，下一次启动可能挂起。再次取出电池以清除全部 RAM，然后从原厂状态重新开始安装。未更改任何 Flash。

## RAM 安装后或使用过程中相机挂起

如果不插 NOVA 存储卡时原厂启动仍正常，请将其视为应用故障：关机，取出 NOVA 存储卡，启动原厂系统，将卡内文件复制到 PC 并校验哈希。哈希正确且仍可重复出现挂起，属于可报告的缺陷；避免反复热插拔。如果持久化 Flash 安装/更新后，即使不插卡相机仍启动失败，请参见下文。

## Flash 更新被驳回或被中断

- 在第一次 `key` 更新期间，RAM 公钥替换是易失性的。如果更新被驳回，让相机完成一次断电再上电循环；原厂 RAM 会重新载入 Panasonic 密钥。验证起始版本为 V1.5，且存储卡根目录中只有由 `flash-card --step key` 准备的、已校验的 `key/G100DV15.bin`。
- 第一次更新成功后，相机应重启并正常工作，但其显示的固件版本预计仍停留在原厂 V1.5 级别。`1.51` 只是已签名容器头中的值；程序版本标记未更改。对于第二次更新，请用 `loader/G100DV15.bin` 容器（头版本 `1.52`）准备 `loader` 卡，并确认相机上的提示。如果第二次更新未被接受但原厂系统仍可运行，这属于应停止并诊断的情形：检查前一次更新是否成功、包哈希及存储卡根目录。
- **如果更新被中断、加载器在早期启动阶段挂起，或相机未能正常启动：** 取出存储卡不会撤销 Flash。不要反复断电重启或盲目重试。该项目没有经过验证的独立恢复方法。恢复用的 `1.53` 容器仅在相机仍能进入官方更新器时可用。这是 [持久化 Flash](flash-mode.md#failure-boundaries) 中描述的 R3 最坏情形。

## NOVA 设置看起来被重置或旧值重新出现

设置存储为 `NOVA.CFG`，以 `NOVA.NEW` 作为上一份经过验证的回退文件。应用先写入 NEW，检查长度/回读，然后写入 CFG；有效的 v2 内容必须与其 `#fnv=` 完整性值匹配。两者均损坏或缺失时 → 使用默认值。保存期间断电可能丢失最新更改；这种回退是有意设计。旧的 headless 文本文件不会被加载。更新时请保留这两个文件。从 NOVA UI 执行重置后，会在离开菜单后写回默认值。

## 我自己的 LUT 未列出或显示异常

- 在相机上使用文档支持的存储卡路径/格式：`.CUB` 文件需要在 `LUTS` 下使用 8.3 短文件名，或者使用 `.GX3` 文件。相机 FAT 驱动不保证支持较长的 `.cube` 文件名。
- 确认文件可读、非空且为受支持的色彩立方体尺寸。17³ 与 33³ 可以转换；65³ 需要 53,736 字节，而当前相机工作区为 34,560 字节，因此会被驳回。6 位 LUT 节点是输出表，而不是传感器位深；它们不承诺提供 14 位捕获。
- 模拟器在主机端转换，并可通过 `NOVA_LUT_PACK` 预览。这并不证明某个给定 CUBE 能在机内被解析。请报告确切文件大小/格式，以及模拟器是否接受该文件。
- 检查输入基础设置：相机风格与 V-Log L 输入会改变外观。Film WB 和色彩混合器也会在最终色彩表之前或与最终表一同叠加。Live LUT 不透明度在每个会话开始时为 100%，且不会被持久化。

## 电池百分比在多个值之间跳变

本预览版本就是这样设计的。UI 显示五个原厂等级：100、75、50、20 和 5。模拟器固定显示 75%。离线调查未能确定可从原厂接口使用的连续剩余电量来源；没有百分比含义的值不会渲染为数字电量条。

## 视频模式失败、录制停止或输出出现伪影

记录确切的模式（OpenGate/宽高比、帧率、编解码器、分辨率）、存储卡型号、持续时长、更改时相机是否正在录制，以及片段能否在相机和 PC 上播放。恢复原厂视频设置，并重试普通模式以隔离该选项。切换 OpenGate 后，先经过一次回放切换，或半按快门以重新初始化管线。V0.913 的启用视频功能已通过硬件验收；在使用已知良好存储卡时出现的可复现故障，是有用的缺陷报告信息。

## Synchro Scan 频率调整无效或看不到闪烁变化

确认你处于受支持的视频曝光模式、录制已停止且 Synchro Scan 开关已开启。V0.913 仅在启用时开放 Frequency 项的编辑/预览；录制期间切换该开关会被驳回。以 0.1 Hz 的步进尝试光源或屏幕的实测频率，并检查条带图案是否移动或消失；报告中请包含光源类型、频率设置和一段短片。

## 报错「固件版本锚点为 `5101`（`0x0151`），预期 `5001`（`0x0150`）」

部分新批次全新出厂的 DC-G100D 预装了更新的小版本固件（`0x0151` / V1.51），即使机身菜单仍显示 `1.5`。安装器在写入前主动中止是保护机制——哪怕小版本更新也可能导致函数偏移、挂载钩子和验签公钥地址变化。**切勿修改脚本强行跳过版本校验，也不要尝试强刷 Flash（有变砖风险）**；松下官方升级器也默认拒绝降级。该批次需等待专门针对 `0x0151` 的地址适配。

## `flash-card` 提示检测到 Git LFS 占位文件或校验失败

如果你是通过 GitHub 的 **Download ZIP** 下载仓库（或未拉取 LFS），`installer/flash_assets/` 下的三个文件只是 130 字节的 LFS 占位文本，不是 100.5 MiB 的真实签名包。请前往 **GitHub Release 附件**下载 **`flash-assets-v1.5.zip`** 并直接解压到仓库根目录，然后重新运行 `flash-card`。

## NOVA 的菜单语言不正确

本预览版本中，干净配置的默认语言是简体中文。打开 Interface settings，选择 English 或 Chinese。仅在备份后，才删除或重置旧的 `NOVA.CFG`；旧的非 v2 格式会回退到默认值。模拟器使用 **L** 或语言选择器切换语言；该热键不是相机控件。

## 仍未解决？

提交 issue 时请包含：

- 相机：`DC-G100D / MC3231`、相机显示的固件版本，以及是否曾安装任何早期原型/补丁。
- 路线与确切步骤：`ram-card`、RAM 会话编号/进度、`flash-card step`、`flash-key`、第一次/第二次/恢复相机更新，或安装后的正常使用。
- 相关时请注明 NOVA 与 Flash 包的版本号或发布名称。
- SD 卡根目录文件列表和文件系统；从任何摘录中移除个人照片和个人 LUT 内容。
- 安装器的确切输出/屏幕消息、你预期发生什么、实际发生了什么，以及干净重启后是否复现。
- 对于 UI/视频问题：页面/选项、进入键、照片或短片（若可以安全分享）。

你也可以通过 **[sodaxunuo@gmail.com](mailto:sodaxunuo@gmail.com)** 联系维护者，或提交 [GitHub issue](https://github.com/SodaPromise/nova-on-g100d/issues)。不要上传私密签名密钥、密钥备份、解密后的官方固件或未经脱敏的整卡镜像。安装器验收字段也列在 [`developer/TESTPLAN.md`](../developer/TESTPLAN.md) 中。
