# Using NOVA

**English** · [简体中文](#zh-cn)


[Home](../README.md) · [First-time installation](installation-first-time.md) · **Using NOVA** · [Features](features.md) · [Troubleshooting](troubleshooting.md)

This guide assumes NOVA v0.908 Preview is already prepared on a supported DC-G100D. For first installation choose
[Temporary RAM](ram-mode.md) first, or read the full [Persistent Flash](flash-mode.md) route before writing Flash.

## Starting NOVA

### Temporary RAM route

1. The card root contains verified `G100DLDR.BIN`. Complete `python -B installer/g100d_installer.py ram` through its
   final hook read-back.
2. Unplug USB, then power-switch OFF→ON with the battery and card still installed. Do not remove the battery.
3. The NOVA startup prompt should appear. While at the home screen, long-hold the configured entry key for about
   550 ms. Default is **DISP.**; the stored choice can be MENU, DISP. or Fn1.
4. NOVA is available for this battery session. A power-switch restart can load it again through the retained RAM
   bootstrap. Removing the battery clears it; reinsert the battery and run `ram` again to reactivate.
5. Opening the menu freezes the NOVA front buffer; closing the menu restores the stock framebuffer. If an application
   failure leaves the camera hung, remove power and the NOVA card, then start stock.

### Persistent Flash route

After both signed updates have completed, every normal boot that mounts SD checks `G100DLDR.BIN`. With a valid app,
NOVA loads into RAM and shows its prompt. Without the file or card, the loader returns to the stock path. Removing the
battery does not remove the installed loader; it only clears temporary NOVA state like any power loss.

## Opening and navigating the menus

| You want to | Do this |
|---|---|
| Open NOVA from stock live view | Hold the configured entry key ~550 ms (default `DISP.`) |
| Move selection | Arrow keys or touch the tile |
| Select / open | `MENU/SET` or touch; in the film shelf, PLAY opens film details |
| Go back | Back/return or swipe from the left edge where supported |
| Close NOVA and return to stock view | From home press PLAY, or back out to home and close with the configured UI control |
| Live peek while adjusting | Short DISP or touch Peek on eligible controls; v0.908 enables it only for the current page/control |
| Rotate or scroll a list | Arrow keys/touch drag; Up on the first Live LUT row wraps to the last row in v0.908 |

### The NOVA menu at a glance

- **Home / film look:** current look, quick tiles, active Live LUT state and battery bars. Selecting the film tile opens
  the shelf; details use PLAY. Applying a film updates the active film indicator. Film strength is saved.
- **Film shelf:** browse camera styles and film canisters. Each entry shows its name and tone curve; film details also
  show the description. 0–100% strength is stored. Film WB is combined with the final colour table for supported looks.
- **Live LUT:** lists the optional pack, built-in entries and card LUTs. Choose a base (camera style or V-Log L); preview
  applies temporarily while adjusting. Global Live LUT opacity is session-shared and starts at 100%; it is not written
  to `NOVA.CFG`.
- **Fine-tune:** the Looks page exposes Strength 0–100%, Film variant, Film WB and WB warmth/tint, Tone tuner
  (contrast, shadows, highlights, midtones, black/white levels), Colour mixer (eight bands, saturation and hue) and
  JPEG Grain for photos with film-default, off, low, standard and strong choices. Integer controls support DISP/touch
  Peek.
- **Overlays:** frame guide (2.39:1, 2:1, 1.85:1, 16:9, 4:3, 1:1, 4:5, 9:16), outside-frame dimming (off–black) and
  safe area (90% action / 80% title).
- **Video:** recording-limit removal, FHD 50/100 Mbps and 4K 125/150 Mbps bitrate controls, 4:3 Open Gate and Synchro
  Scan. The frequency item can be edited/previewed only while Synchro Scan is enabled and recording is not active.
- **Interface / About:** Simplified Chinese / English, four accent colours, MENU / DISP. / Fn1 hold-to-open choice,
  live-view status chip, screen startup indicator and touch control; About shows version, model, firmware, shutter
  count, power count and credits. Earlier lab counters and night-red tools are removed from the visible v0.908 UI;
  some saved fields remain for compatibility.

The full feature/evidence list is [Features](features.md). A few controls visible in upstream GX80 NOVA are deliberately
not included in this G100D preview; their absence reflects the tested port scope, not an invitation to patch tables by
hand.

## SD card files

| File | Required | Meaning |
|---|---|---|
| `G100DLDR.BIN` | Yes for NOVA | v0.908 application, 413,216 B in this candidate. The loader checks `G100` and reads it into RAM. |
| `NOVALUTS.BIN` | Optional | 721,120 B pack with 326 film LUT records; two built-in V-Log entries remain without it. |
| `NOVA.CFG` | Automatic | Version-2 settings text with length/read-back/FNV protection. Preserve across app updates. |
| `NOVA.NEW` | Automatic | Previous verified generation kept as fallback. Prefer a complete CFG; fall back to NEW when CFG is torn or invalid. |
| `NOVA.RUN` | Automatic | Boot progress/crash-loop marker: `starting`, `ready`, `skipped`, `failed`. Move it away before a clean first install. |
| `LUTS/*.CUB`, `LUTnn.GX3` | Optional | Card-side user LUT formats; see [Features](features.md#tone-colour-mixer-and-live-lut). |
| `G100DV15.bin` | Update only | One project Flash package prepared by `flash-card`; not a user settings file. For restore, remove the NOVA app first. |

The card reader/writer is the camera. Do not pull the card or remove power while the camera may be writing a photo,
settings, or a Flash update.

## Settings and updates

- NOVA marks itself dirty when settings change. While the menu is closed, not recording, and the framebuffer/input are
  idle, it waits about four seconds, then attempts the double-file save. Failures retry with a longer backoff. Menu or
  recording activity postpones the write.
- To update the app, power down, replace `G100DLDR.BIN` and optionally `NOVALUTS.BIN` with a newer verified release, and
  leave `NOVA.CFG`/`NOVA.NEW` in place. Rename or move `NOVA.RUN` only when diagnosing repeated startup failures.
- Reset from the NOVA UI restores defaults; it then writes them to both config files after exit. Back up a custom setup
  first if you want to keep it.
- Battery removal during a settings write can leave the main file incomplete; the two-file mechanism intentionally keeps
  the previous verified NEW generation. File-system journaling/FAT power-loss behavior is not guaranteed; avoid
  removing power during card activity.

## Turning NOVA off

- **Temporary RAM:** remove the battery. Card files and settings stay. For a reversible stop
  before restart, `python -B installer/g100d_installer.py ram --restore-hook` puts the original RAM call back.
- **Persistent Flash, temporarily:** power down, remove the card or move `G100DLDR.BIN` off the root, and boot. The
  loader returns to stock. Put the verified app back to re-enable NOVA; no Flash write is needed.
- **Persistent Flash, official contents back:** move `G100DLDR.BIN` to a computer backup and run
  `python -B installer/g100d_installer.py flash-card --step restore --sd E:\`. Insert the recovery card, press PLAYBACK
  and confirm on camera. This writes Flash once and removes the project loader/public key. It is not an independent
  brick recovery tool.

## If a start goes wrong

A momentary NOVA boot prompt that disappears can be the normal timeout, an open menu/off state or the crash-loop
breaker. If it repeats: power down, remove the NOVA card, restart stock, and inspect the card files and app hash with
[Troubleshooting](troubleshooting.md). Do not assume repeatedly reflashing will fix a card-side problem. For a
persistent-route camera that fails before normal operation, follow the
[Flash failure boundaries](flash-mode.md#failure-boundaries).

---

<a id="zh-cn"></a>
# 使用 NOVA

[首页](../README.md) · [首次安装](installation-first-time.md) · **使用 NOVA** · [功能](features.md) · [故障排查](troubleshooting.md)

本指南假定 NOVA v0.908 Preview 已在一台受支持的 DC-G100D 上准备完成。首次安装时，请先选择[临时 RAM](ram-mode.md)，或者在写入 Flash 前阅读完整的[持久 Flash](flash-mode.md)路线。

## 启动 NOVA

### 临时 RAM 路线

1. 存储卡根目录包含经验证的 `G100DLDR.BIN`。完整执行 `python -B installer/g100d_installer.py ram`，直到最终的钩子回读完成。
2. 拔下 USB，然后在电池和存储卡仍安装着的情况下，将电源开关 OFF→ON。不要取出电池。
3. 应出现 NOVA 启动提示。在主屏幕时，长按已配置的进入按键约 550 ms。默认是 **DISP.**；保存的选项可以是 MENU、DISP. 或 Fn1。
4. 本次电池会话期间可以使用 NOVA。通过保留在 RAM 中的引导程序，电源开关重启后可再次加载它。取出电池会将其清除；重新装入电池并再次运行 `ram` 以重新激活。
5. 打开菜单会冻结 NOVA 前缓冲区；关闭菜单会恢复原厂帧缓冲区。如果应用故障导致相机卡死，请断开电源并取出 NOVA 卡，然后启动原厂系统。

### 持久 Flash 路线

在两个签名更新都完成后，每次挂载 SD 的正常启动都会检查 `G100DLDR.BIN`。存在有效应用时，NOVA 会加载到 RAM 并显示其提示。若该文件或存储卡不存在，加载器会返回原厂路径。取出电池不会移除已安装的加载器；它只会像任何断电一样清除临时 NOVA 状态。

## 打开和导航菜单

| 你想要 | 操作 |
|---|---|
| 从原厂实时取景打开 NOVA | 按住已配置的进入按键约 550 ms（默认 `DISP.`） |
| 移动选择 | 方向键或触摸磁贴 |
| 选择 / 打开 | `MENU/SET` 或触摸；在胶片架中，PLAY 打开胶片详情 |
| 返回 | Back/return，或在支持的情况下从左侧边缘滑动 |
| 关闭 NOVA 并返回原厂取景 | 在主屏幕按 PLAY，或逐级返回主屏幕并使用已配置的 UI 控件关闭 |
| 调整时实时窥视（Peek） | 短按 DISP，或在符合条件的控件上触摸 Peek；v0.908 仅为当前页面/控件启用该功能 |
| 旋转或滚动列表 | 方向键/触摸拖动；在 v0.908 中，在第一个 Live LUT 行按 Up 会回绕到最后一行 |

### NOVA 菜单概览

- **Home / film look：**当前外观、快捷磁贴、活动 Live LUT 状态和电池电量格。选择胶片磁贴会打开胶片架；详情使用 PLAY。应用胶片会更新当前胶片指示器。胶片强度（Strength）会被保存。
- **Film shelf：**浏览相机风格与胶片暗盒。每个条目显示其名称和色调曲线；胶片详情还会显示说明。会保存 0–100% 的强度。对于受支持的外观，Film WB 会与最终颜色表结合。
- **Live LUT：**列出可选包、内置条目和卡上 LUT。选择一个基础（相机风格或 V-Log L）；调整时预览会临时应用。全局 Live LUT 不透明度在同一会话内共享，初始为 100%；不会写入 `NOVA.CFG`。
- **Fine-tune：**Looks 页面提供 Strength 0–100%、Film variant、Film WB 和 WB warmth/tint、Tone tuner（contrast 对比度、shadows 阴影、highlights 高光、midtones 中间调、black/white levels 黑/白电平）、Colour mixer（八个频段；saturation 饱和度、hue 色相）以及用于照片的 JPEG Grain，后者可选 film-default（胶片默认）、off（关闭）、low（低）、standard（标准）、strong（强）。整数型控件支持 DISP/触摸 Peek。
- **Overlays：**frame guide（构图参考线：2.39:1、2:1、1.85:1、16:9、4:3、1:1、4:5、9:16）、outside-frame dimming（画幅外调暗，off–black）和安全区域（safe area：90% action / 80% title）。
- **Video：**解除录制时长限制、FHD 50/100 Mbps 和 4K 125/150 Mbps 比特率控制、4:3 Open Gate 与 Synchro Scan。频率项只有在启用 Synchro Scan 且未在录制时才可编辑/预览。
- **Interface / About：**简体中文 / English、四种强调色、MENU / DISP. / Fn1 长按打开选项、实时取景状态标签、屏幕启动指示器和触摸控制；About 显示版本、型号、固件、快门计数、通电次数和致谢。早期实验室计数器与夜间红光工具已从可见的 v0.908 UI 中移除；部分已保存字段仍为兼容性保留。

完整的功能/证据清单见[功能](features.md)。上游 GX80 NOVA 中可见的少数控件被有意排除在此 G100D 预览版之外；它们未包含在内反映的是经过测试的移植范围，并不表示可以手动修补这些表。

## SD 卡文件

| 文件 | 必需性 | 含义 |
|---|---|---|
| `G100DLDR.BIN` | 对 NOVA 为必需 | 此候选版本中的 v0.908 应用程序，413,216 B。加载器检查 `G100` 并将其读入 RAM。 |
| `NOVALUTS.BIN` | 可选 | 721,120 B 的包，含 326 条胶片 LUT 记录；没有它时仍保留两个内置的 V-Log 条目。 |
| `NOVA.CFG` | 自动 | 带长度/回读/FNV 保护的版本 2 设置文本。应用更新时请保留。 |
| `NOVA.NEW` | 自动 | 保留上一代经验证的设置作为回退。优先使用完整的 CFG；当 CFG 写入不完整或无效时回退到 NEW。 |
| `NOVA.RUN` | 自动 | 启动进度/崩溃循环标记：`starting`、`ready`、`skipped`、`failed`。在干净的首次安装前将它移走。 |
| `LUTS/*.CUB`、`LUTnn.GX3` | 可选 | 卡端用户 LUT 格式；见[功能](features.md#tone-colour-mixer-and-live-lut)。 |
| `G100DV15.bin` | 仅用于更新 | 由 `flash-card` 准备的一个项目 Flash 包；不是用户设置文件。恢复时，请先移除 NOVA 应用。 |

存储卡读写器就是相机。当相机可能正在写入照片、设置或 Flash 更新时，不要拔出卡或断开电源。

## 设置与更新

- 设置发生变化时，NOVA 会将自身标记为 dirty（有未保存更改）。当菜单已关闭、未在录制且帧缓冲区/输入空闲时，它会等待约四秒，然后尝试双文件保存。失败后会以更长的退避时间重试。菜单或录制活动会推迟写入。
- 更新应用时，请关机，用较新的经验证版本替换 `G100DLDR.BIN`，并可选地替换 `NOVALUTS.BIN`，同时保留 `NOVA.CFG`/`NOVA.NEW` 不动。仅在诊断反复启动失败时重命名或移动 `NOVA.RUN`。
- 从 NOVA UI 执行重置会恢复默认值；随后它会在退出后将默认值写入两个配置文件。如需保留自定义设置，请先备份。
- 设置写入期间取出电池可能使主文件不完整；双文件机制有意保留上一代经验证的 NEW。文件系统日志/FAT 的断电行为不作保证；避免在存储卡活动期间断开电源。

## 关闭 NOVA

- **临时 RAM：**取出电池。卡上文件和设置保留。若要在重启前进行可逆停止，`python -B installer/g100d_installer.py ram --restore-hook` 会恢复原厂 RAM 调用。
- **持久 Flash，临时停用：**关机，取出存储卡或将 `G100DLDR.BIN` 移出根目录，然后启动。加载器会返回原厂路径。将经验证的应用放回即可重新启用 NOVA；无需写入 Flash。
- **持久 Flash，恢复官方内容：**将 `G100DLDR.BIN` 移到计算机备份，并运行 `python -B installer/g100d_installer.py flash-card --step restore --sd E:\`。插入恢复卡，按 PLAYBACK 并在相机上确认。这会写入 Flash 一次，并移除项目加载器/公钥。它不是独立的变砖恢复工具。

## 如果启动出错

短暂出现随后消失的 NOVA 启动提示，可能只是正常超时、菜单已打开或 NOVA 已关闭，也可能来自崩溃循环熔断机制。若提示反复出现：关机，取出 NOVA 存储卡，重新启动原厂系统，并参照[故障排查](troubleshooting.md)检查卡上的文件和应用哈希。不要假定反复重刷就能解决卡端问题。对于持久路线相机，如果它在正常运行前就启动失败，请遵循 [Flash 故障边界](flash-mode.md#failure-boundaries)。

