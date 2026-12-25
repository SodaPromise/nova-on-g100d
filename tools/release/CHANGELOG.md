# Changelog

**English** · [简体中文](#zh-cn)


## V0.913 Preview (2026-12-25)

### G100D-exclusive photo tools
- **3rd-party electronic lens EFC shutter unlock (`Tools → 3rd-party lens EFC`, hardware-verified)**:
  - Unlocks Electronic Front Curtain (`EFC`) shutter for 3rd-party electronic M43 lenses that Panasonic's stock V1.5 firmware normally locks to electronic shutter (`ESHTR`) only.
  - Hooks both the shutter-mode capability bitmask and the `AUTO` shutter selector (`EFC` ≤ 1/500 s, `ESHTR` above), refreshes the stock Shutter Type menu immediately on toggle, and reverts cleanly to stock restrictions when disabled.
- **In-camera LiveND *(Beta)* (`Tools → LiveND (Live Composite)`, `livend_g100d.c`)**:
  - **Principle**: hooks all three G100D Live View Composite 12-bit packed RAW merge workers (`0x04DE5090` / `0x04DE5222` / `0x04DE53CA`, 10 pixels / 16 B) and replaces stock lighten-only (`max`) blending with an unbiased Q16 running average (`acc + round((cur - acc) / N)`) using stochastic rounding. Brightness stays locked to single-frame exposure (simulating a physical ND filter) while moving water, clouds, or crowds average into smooth long-exposure motion directly inside the camera's native **12-bit RAW (RW2) + JPEG** pipeline (`+0.058 LSB` mean bias across 64 frames, exact black/white preservation in ARM Unicorn verification).
  - **Modes & auto-stop**: `Off`, `Unlimited` (manual stop with shutter button), `ND4 (4f)`, `ND8 (8f)`, `ND16 (16f)`, `ND32 (32f)`, and `ND64 (64f)`. When a target ND frame count is selected, NOVA freezes further blending upon reaching the target and injects a 6-scan shutter pulse (with `g_livend_merged_frame` race guard) to stop and save automatically.
  - **Beta usage & caveats**:
    - Requires **M** mode + **Photo → Live View Composite** on a tripod (no handheld frame alignment); pick a single-frame shutter speed that exposes the scene normally, press **Start**, and press the shutter.
    - Explicitly marked **Beta**: relies on G100D's Live View Composite exposure cadence and has been exhaustively verified in ARM Unicorn offline tests while broader real-world camera feedback is collected. Turn LiveND `Off` before shooting traditional lighten-only star-trail / fireworks Live View Composite.

### 100% complete S9 Menu wiring (`beta` branch, 176 / 176 native items)
- Wired all **48** remaining native G100D menu items (100% coverage alongside the existing 88 popups + 40 native pages; the 5 stock My Menu management rows `#157..#161` are superseded by S9's unified My Menu):
  - **28 direct native app handovers**: `Live View Composite`, `Multiple Exposure`, `Stabilizer (Photo/Video)`, `Scene Switch`, `Filter Effect`, 5 stock confirmation screens (`Format`, `Pixel Refresh`, `No. Reset`, `Reset`, `Reset Network Settings` — handed straight to stock UI, never auto-confirmed), and all **17 Playback tools** (`Slide Show`, `Protect`, `Rating`, `Title Edit`, `RAW Processing`, `4K Photo Bulk Saving`, `Light Composition`, `Sequence Composition`, `Clear Retouch`, `Text Stamp`, `Resize`, `Cropping`, `Rotate`, `Video Divide`, `Time Lapse Video`, `Stop Motion Video`, `Delete All`).
  - **20 stock Level-3 sub-list items** (`4K Live Cropping`, `Min. Shtr Speed`, `Self Timer`, `HDR`, `Snap Movie`, `AF Custom Setting(Video)`, `Mic Level Adj.`, `MF Assist`, `Constant Preview`, `Peaking`, `Histogram`, `Guide Line`, `Frame Marker`, `Zebra Pattern`, `Face Recog.`, `Profile Setup`, `Cust.Set Mem.`, `Demo Mode`, `Face Rec Edit`): opens Panasonic's native Level-3 sub-list (`APP=2` or Custom `APP=171` via `0x04D1C7CC` sub-group lookup, supporting nested `SET` sub-screens) and resumes S9 cleanly when exiting back to Level-2.
  - **Smart exit handling**: starting Live View Composite / Multiple Exposure (`APP=1`) or exiting a Playback tool straight to Playback view (`APP=3`) closes S9 cleanly instead of covering live view; pressing Back (`APP=2` / `APP=171`) resumes S9 on the active item.

### Dual release editions
- **Standard (`dist/firmware-v0.913/G100DLDR.BIN`, 279,828 B)**: classic NOVA + 448-slot Chinese glyph cache (`45,568 B` free).
- **S9 Menu Beta (`dist/firmware-v0.913/beta/G100DLDR.BIN`, 360,316 B)**: 100% wired S9 Chinese unified menu + 208-slot Chinese glyph cache (`2,208 B` free).

## V0.912 Preview (2026-12-23)

### G100D-exclusive optical diffusion & film halation (JPEG)
- **Optical Highlight Diffusion (`Highlight diffusion` / Ricoh HDF & Black Mist look)**: `Off`, `Subtle (1/8)`, `Medium (1/4)`, `Strong (1/2)` under *Looks → Grain and texture*. Hooks G100D's asynchronous still-JPEG filter pipeline (`sfw_imgfilter.c` @ `0x04DBD87E`) using a pure-integer peak-channel extractor (`max(Y, R, B)` in signed MC3231 YCbCr), dual-lobe optical PSF (tight core + wide atmospheric veil), colour-coupled soft compression, and zero-span culling so shadows and midtones stay razor-sharp while lights bloom with their true colour.
- **CineStill 800T-style Film Halation (`Film halation`)**: `Off`, `Subtle`, `Strong` — generates a warm red-orange halo ring around intense specular borders while keeping bright cores clean white.
- **Coexistence & zero static BSS**: works standalone (bypassing OEM grain's 39 MiB noise allocation via hardware DMA copy) or stacked together with native JPEG grain and any Film LUT; transiently borrows <1 MiB from OEM DRAM pool `0x04DF78A8(0x10)` with zero static RAM footprint, per-shot snapshot latching (`g_shot_hdf`/`g_shot_hal`), and clean original-photo fallback on allocation failure.

### Usability bug fixes
- **Fast, reliable `NOVA.CFG` auto-save**: aligned `nova_fs_ok()` to gate only on shutter press (3 s) and recording stop (2 s) instead of all menu keys; restored immediate save on menu close (`~0.2 s`); added a 1.2 s idle in-menu background auto-save so powering off directly from the menu still preserves changed films and settings.
- **Contextual rear-dial mapping**: fixed rear dial mapping so CCW/CW scrolls Up/Down (`K_UP`/`K_DOWN`) across all vertical list screens (S9 Menu, Home, Live LUT, Video, Overlays, Fine-tune, Interface, Tools) while physical Left/Right modifies the selected item; horizontal Film Shelf, Film Detail, and compact live-preview strip keep Left/Right dial scrolling.

### Dual release editions
- **Standard (`dist/firmware-v0.912/G100DLDR.BIN`, 276,208 B)**: classic NOVA + 448-slot Chinese glyph cache (`49,216 B` free).
- **S9 Menu Beta (`dist/firmware-v0.912/beta/G100DLDR.BIN`, 356,244 B)**: S9 Chinese unified menu + 240-slot Chinese glyph cache (`544 B` free).

## V0.911 Preview (2026-12-23)

### Dual release editions (slimmed & expanded cache)
- **Standard (`dist/firmware-v0.911/G100DLDR.BIN`, 271,144 B, −124.3 KiB vs V0.91)**: classic NOVA only with all S9 code/assets stripped at compile time (`s9_std_stub.c`) and an expanded **448-slot / 60 KiB** O(1) hash-indexed LRU Chinese glyph cache.
- **S9 Menu Beta (`dist/firmware-v0.911/beta/G100DLDR.BIN`, 351,176 B, −44.3 KiB vs V0.91)**: adds the Lumix S9-style Chinese unified menu on short `MENU` with an expanded **240-slot / 33 KiB** O(1) hash-indexed LRU Chinese glyph cache.

### Stability & GX85-parity bug fixes
- Fixed power-off warm-restart freeze when shutting down while S9 Menu is open (clean unhook on `nova_task` start and crash-loop skip, plus atomic 32-bit aligned hook patching).
- Added G100D native **V-Log L** auto-bypass (`0x0865F434` / Custom style `0x0865F43E`): skips simulated V-Log curve & black lift when real V-Log L is active, preventing double V-Log while keeping GX85-equivalent emulation under Standard and other styles.
- Fixed Film Shelf & Live LUT direct live preview (`Try live` / `DISP`): entering peek mode now immediately applies the highlighted film, LUT, or `Off` selection without requiring a left/right step first.
- Wired `p_recording()` to G100D's real `evm_recmovr.c` state flags so menu open and recording-unsafe actions are reliably blocked during video recording.
- Added OpenGate ↔ 4K Photo dual-flag guard (`0x08662A3C` bit 9 + `0x0865FA10`): blocks enabling OpenGate during 4K Photo mode and auto-disables OpenGate with a notice if switched into 4K Photo mode.
- Fixed `Fn1` long-press key leak by masking `kbuf[2]` edge bits during long-press hold.
- Hardened `.cube` non-4-byte-aligned reads, `NOVA.CFG` write/verify checks, and watchdog heartbeats across SD I/O and visibility reapply.

### Firmware slimming & smooth UI rendering
- Pruned unused accented-Latin glyphs/kerning and unused icons, RLE-compressed active UI icons, guarded test-only `FARPOOL` arrays, and compile-time stripped S9 from Standard.
- Upgraded Chinese glyph cache to 128-bucket O(1) hash lookup + true LRU eviction + arena hot-glyph skip, eliminating FIFO cache thrashing on secondary-screen → Home returns (`81 / 78` IPC misses → `0`).
- Added two-phase pre-warm rendering (`g_prewarm_only`) so missing Chinese glyphs load before Band 0 writes to the live OSD framebuffer.
- Added ARMv7 `uhadd8` 4:3 scaler (`scale43_fast.h`) with source-side OSD conversion, flat-span fast path, direct `d0` writes, and per-4-row (`15 KiB < 32 KiB L1`) lockless `DCCMVAC + dsb sy` flush for Classic NOVA (keeping S9 end-of-frame merged flush).
- Switched UI animation timing to G100D's real 1.6875 MHz hardware down-counter for exact 1:1 spring speed.
- Optimized bit-exact SWAR `blend()`/`fill_span()` (3.2×), row-hoisted fixed-point `can_backdrop()`/`can_stage()` (2.1×), band-culled $O(N)$ `ui_wrap()` (6.3×), 8-word `g_band_hash()`, `BAND_H` 12→24, and removed the 220 ms `tr_on` screen-switch dim fade.

## V0.91 Preview (2026-12-22)

### Dual release editions
- **Standard (`main` branch)**: classic NOVA only (`G100DLDR.BIN`, 395,464 B); short `MENU` always opens the stock Panasonic menu.
- **S9 Menu Beta (`beta` branch)**: adds the Lumix S9-style Chinese unified menu on short `MENU` (`beta/G100DLDR.BIN`, 395,468 B), while long-pressing the configured shortcut still opens classic NOVA. Both editions lock their menu mode independently of `NOVA.CFG`.

### Fixes & improvements
- Fixed a consistent freeze when switching back to the stock LUMIX `STD` Photo Style from any loaded film.
- Added instant half-shutter (`S1`) exit from any NOVA screen back to live view and autofocus.
- Temporarily removed unstable experimental high-bitrate video options (FHD bitrate boost and 4K bitrate control).
- Unified `OpenGate` naming in the UI and reduced redundant live-view status chip redraws.
- S9 Menu Beta renders Chinese text directly via the camera's own stock font service (UI-task serialized with an in-RAM glyph cache; no external font file needed), bridges 40 native sub-screens, fixes the cold-boot Photo Style exit reboot, and batches dirty-band flushes.

### Installer & hardware acceptance
- **Full Persistent Flash closed-loop workflow (`flash-key` → 1.51 → 1.52 → 1.53 official restore) verified end-to-end on real DC-G100D V1.5 hardware by the maintainer.**
- Upgraded `flash-key` to two resumable sessions (`16 + 16` halfwords, ≤20 USB commands per session) matching the RAM route's safe budget.
- Added Git LFS pointer detection in `flash-card` and switched Flash container distribution primarily to GitHub Release attachment `flash-assets-v1.5.zip` (17/17 offline installer tests passing).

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

## V0.913 Preview（2026-12-25）

### G100D 独家拍摄工具
- **副厂镜头电子前帘快门解锁（`工具 → 副厂镜头电子前帘`，已实机验证通过）**：
  - 解除松下原厂 V1.5 固件对带电子触点副厂 M43 镜头锁死“仅电子快门（`ESHTR`）”的限制，解锁 **电子前帘快门（`EFC`）**。
  - 同时接管快门类型能力位与 `AUTO` 自动快门选择逻辑（≤ 1/500 s 自动走电子前帘，高于 1/500 s 自动切电子快门），开启/关闭即时刷新原厂「快门类型」菜单，关闭即完整还原原厂限制。
- **机内 LiveND 减光滤镜 *（Beta 实验功能）*（`工具 → LiveND (实时合成)`，`livend_g100d.c`）**：
  - **实现原理**：挂接 G100D 原厂「实时视图合成」底层全部 3 条 12-bit 打包 RAW（10 像素 / 16 字节）合成工作通道（`0x04DE5090` / `0x04DE5222` / `0x04DE53CA`），将原本的“只取更亮像素（`max`，星轨/光绘模式）”替换为 **Q16 无偏滑动平均 + 随机舍入（Stochastic Rounding）**（`acc + round((cur - acc) / N)`）。合成过程中整体亮度保持与单帧曝光一致（等效物理 ND 减光镜），同时将水流、云层、行人/车流实时平均成丝滑长曝光，最终由机身原生管线直接保存 **真 12-bit RAW（RW2）+ JPEG**（ARM Unicorn 64 帧实测平均偏差仅 `+0.058 LSB`，纯黑/纯白像素零漂移）。
  - **档位与自动停拍**：支持 `关`、`不限`（手动再按快门停拍）及 `ND4 (4帧)`、`ND8 (8帧)`、`ND16 (16帧)`、`ND32 (32帧)`、`ND64 (64帧)` 六个预设等效档位；达到目标帧数后立即冻结画面累加，并注入 6 扫描周期的虚拟快门脉冲自动结束合成并保存（带 `g_livend_merged_frame` 帧竞态保护）。
  - **Beta 说明与使用指南**：
    - 使用方法：① 在 NOVA `工具 → LiveND (实时合成)` 选择 `不限` 或 `ND4`–`ND64`；② 拨盘切到 **M 档**、上架三脚架，打开原厂菜单或 S9 菜单的 **`照片 → 实时视图合成`**；③ 调好单帧正常曝光快门（如 1/2 秒–2 秒）→ 点 **开始** → 按快门开拍（可实时预览丝滑拉丝，到帧自动停拍或随时再按快门提前结束）。
    - **Beta 提示**：本功能当前明确标注为 **Beta 实验功能**，依赖原厂「实时视图合成」拍摄节奏（仅支持 M 档与对应单帧快门档位，不支持手持机内对齐，强烈建议配三脚架）；已完成完整 ARM Unicorn 端到端精度与停拍逻辑验证，实机多场景手感仍在持续打磨。拍摄传统“变亮叠加”星轨/烟花时，请先将 LiveND 切回 `关`。

### S9 菜单全部原厂项目 100% 完整打通（`beta` 分支，176 / 176 项）
- 补齐此前 S9 菜单剩余的全部 **48 项**原厂菜单（与原有的 88 项直接弹窗 + 40 项原厂专页合计 176 / 176 项全通；原厂 5 项“我的菜单”管理条目 `#157..#161` 由 S9 统一“我的菜单”替代）：
  - **28 项直连原厂功能页**：`实时视图合成`、`多重曝光`、`稳定器（照片/视频）`、`场景切换`、`滤镜效果`，5 项设置确认页（`格式化`、`像素更新`、`号码重设`、`重设`、`重置网络设置`——直接移交原厂确认页由用户自行操作，绝不代确认），以及**回放页全部 17 项工具**（`幻灯片放映`、`保护`、`等级`、`编辑标题`、`RAW 处理`、`4K 照片批量保存`、`光线组合`、`序列合成`、`清除修饰`、`文字印记`、`调整大小`、`剪裁`、`旋转`、`视频分割`、`定时视频`、`定格视频`、`删除所有图像`）。
  - **20 项原厂三级子列表**（`4K 实时裁剪`、`最慢快门速度`、`自拍定时器（照片/视频）`、`HDR`、`视频快照`、`AF 自定义设置（视频）`、`录音电平设置`、`MF 辅助`、`始终显示预览`、`峰值`、`直方图`、`坐标线`、`相框标记`、`斑纹样式`、`个人识别`、`配置文件设置`、`自定义设置存储`、`演示模式`、`个人识别编辑`）：自动拉起松下原厂三级子菜单（`APP=2` 或通过 `0x04D1C7CC` 自动匹配分组的自定义 `APP=171`，完整支持内嵌 `SET` 子页），设完或按返回无缝回到 S9 菜单原条目。
  - **智能返回判定**：在 `实时视图合成` / `多重曝光` 点“开始”直入取景（`APP=1`）或回放工具直退回放画面（`APP=3`）时，S9 菜单自动干净收起不挡画面；按返回退回原厂菜单（`APP=2` / `APP=171`）时无缝恢复 S9 菜单。

### 双版本成品
- **标准版（`dist/firmware-v0.913/G100DLDR.BIN`，279,828 B）**：经典 NOVA + 448 槽中文字库缓存（余 `45,568 B`）。
- **S9 菜单 Beta 版（`dist/firmware-v0.913/beta/G100DLDR.BIN`，360,316 B）**：100% 全通 S9 中文统一菜单 + 208 槽中文字库缓存（余 `2,208 B`）。

## V0.912 Preview（2026-12-23）

### G100D 独家自研：高光扩散（HDF / 黑柔）与胶片红晕（Halation）
- **高光扩散（`高光扩散 (HDF)`，类理光 HDF / 黑柔 1/8–1/2）**：提供 `关 / 柔 (1/8) / 中 (1/4) / 强 (1/2)` 四档（位于「色彩与胶片 → 颗粒与柔光」）。挂接 G100D 后台静态 JPEG 滤镜管线（`sfw_imgfilter.c` @ `0x04DBD87E`），纯整数实现峰值通道高光提取（适配 MC3231 有符号 `s8 Cb/Cr`，霓虹灯与红尾灯均可真实晕光）、1/16 双尺度光学 PSF（紧致灯芯 + 宽幅柔雾）、色彩耦合柔和压缩与零跨度剔除，暗部与中间调保持 100% 锐利、高光按光源本色自然扩散。
- **胶片红晕（`胶片红晕 (Halation)`，类 CineStill 800T）**：提供 `关 / 弱 / 强` 三档，在强高光紧贴的暗边区域生成紧致红橙色晕光环，同时保持高亮灯芯纯白。
- **共存与零静态内存**：仅作用于静态 JPEG（不改 RAW / 不影响视频）；可单独开启（通过原厂硬件 DMA 拷贝跳过原厂颗粒 39 MiB 分配），也可与任意胶片 LUT 及原生 JPEG 颗粒同时叠加；按张向原厂池 `0x04DF78A8(0x10)` 临时借用 <1 MiB 显存并立即释放（零静态 `.bss`），具备逐张快照防按 MENU 竞态与分配失败保留干净原图兜底。

### 关键体验 Bug 修复
- **自动保存提速与菜单内兜底**：修正 `nova_fs_ok()` 仅在快门按下（3 秒）与录像停止（2 秒）后冷却，不再被普通菜单按键卡住 4 秒；补回退出菜单立即落盘（~0.2 秒保存）；新增菜单内停手 1.2 秒自动后台保存，改完胶片直接开着菜单关机也能保住设置。
- **转盘上下文按键映射修复**：修复所有竖向列表界面（S9 各级菜单、NOVA 首页、Live LUT、视频、叠加显示、微调、界面、工具）中转盘逆时针/顺时针统一为**上下切换选项（`K_UP`/`K_DOWN`）**，方向键左/右负责修改选项状态或跳分组；胶片架、胶片详情与实时预览精简条等横向界面保持转盘左/右翻胶卷。

### 双版本成品
- **标准版（`dist/firmware-v0.912/G100DLDR.BIN`，276,208 B）**：经典 NOVA + 448 槽中文字库缓存（余 `49,216 B`）。
- **S9 菜单 Beta 版（`dist/firmware-v0.912/beta/G100DLDR.BIN`，356,244 B）**：S9 中文统一菜单 + 240 槽中文字库缓存（余 `544 B`）。

## V0.911 Preview（2026-12-23）

### 双版本瘦身与字库扩容
- **标准版（`dist/firmware-v0.911/G100DLDR.BIN`，271,144 B，较 V0.91 缩减 124.3 KiB）**：编译期彻底剥离 S9 代码与资源（`s9_std_stub.c`），配备扩容后的 **448 槽 / 60 KiB** O(1) 哈希 LRU 中文字库缓存。
- **S9 菜单 Beta 版（`dist/firmware-v0.911/beta/G100DLDR.BIN`，351,176 B，较 V0.91 缩减 44.3 KiB）**：短按 `MENU` 呼出 S9 中文统一菜单，配备扩容后的 **240 槽 / 33 KiB** O(1) 哈希 LRU 中文字库缓存。

### 稳定性与 GX85 对齐修复
- 修复开着 S9 菜单直接关机后热重启（电源开关 OFF→ON）卡死的问题（启动与崩溃跳过路径完整还原钩子 + 32 位对齐原子补丁）；
- 新增 G100D 原厂 **V-Log L** 自动识别防双重叠加（检测 `0x0865F434` 及自定义格调 `0x0865F43E`），开启原厂真 V-Log L 时自动跳过模拟曲线与抬黑，1:1 裸套还原 `.CUB` LUT，在标准等普通格调下仍保持与 GX85 一致的完整模拟；
- 修复胶片架与实时 LUT 直接按 `DISP` / 点「实时预览」不生效的 Bug（进入预览立即应用当前光标所选胶片、LUT 或「关闭」行，预览内切到「关闭」行同步关闭 LUT）；
- 修复录像状态检测 `p_recording()`（对接 `evm_recmovr.c` 真实标志），录像中可靠拦截菜单呼出与不安全操作；
- 补齐 OpenGate 与 4K 照片模式双向互斥保护（`0x08662A3C` bit 9 + `0x0865FA10`）：4K 照片下禁止开启 OpenGate，开着 OpenGate 切入 4K 照片时自动关闭并提示；
- 修复长按 `Fn1` 呼出 NOVA 时 `kbuf[2]` 边沿未屏蔽导致的按键泄漏；
- 加固 `.cube` 非对齐读取、`NOVA.CFG` 写入校验与 SD I/O / 图层刷新期间的看门狗喂狗保护。

### 固件瘦身与界面丝滑刷新优化
- 裁剪未用重音拉丁字形/字距与未引用图标、图标 4-bit RLE 压缩、收拢测试用 `FARPOOL` 数组，并在标准版剥离 S9 模块；
- 字库缓存升级为 128 桶 O(1) 哈希查表 + 真 LRU 淘汰 + arena 热字跳过，彻底解决胶片页/视频设置/实时 LUT 退回主菜单时的 FIFO 缓存雪崩（字库跨任务 IPC 未命中 `81 / 78 次 → 0 次`）；
- 新增两阶段「先预热缺字，再写显存」（`g_prewarm_only`），冷启动或切页时先静默加载缺失汉字再一次性高速刷屏，消除边等字边从上往下卡顿加载；
- 新增 ARMv7 `uhadd8` 4:3 缩放器（`scale43_fast.h`，不碰浮点/NEON 寄存器），源端转 OSD 字节序 + 纯色快路径 + `d0` 直写，Classic NOVA 改用每 4 行（`15 KiB < 32 KiB L1`）无锁 `DCCMVAC + dsb sy` 流式刷出消除大块波纹，S9 菜单保留帧末合并刷出；
- 接入 G100D 真实 1.6875 MHz 硬件自由计数定时器，实现 1:1 真实时间动画配速；
- 软件渲染热路径全面提速：逐位精确 SWAR `blend()`/`fill_span()`（3.2×）、行外提无除法 `can_backdrop()`/`can_stage()`（2.1×）、条带裁剪与 $O(N)$ 中文换行 `ui_wrap()`（6.3×）、8 字展开 `g_band_hash()`、`BAND_H` 12→24，并移除切屏 220ms 全屏淡入黑幕 `tr_on`。

## V0.91 Preview（2026-12-22）

### 双版本并行发布
- **标准版（`main` 分支）**：仅保留经典 NOVA（`G100DLDR.BIN`，395,464 B），短按 `MENU` 始终进入松下原厂菜单。
- **S9 菜单 Beta 版（`beta` 分支）**：短按 `MENU` 进入 Lumix S9 风格中文统一菜单（`beta/G100DLDR.BIN`，395,468 B），长按自定义快捷键仍进入经典 NOVA。两版各自锁定菜单模式，不受旧 `NOVA.CFG` 干扰。

### 修复与改进
- 修复任意胶片下切回 LUMIX 原厂 `STD` 格调固定卡死的问题；
- 新增任意 NOVA 界面半按快门（`S1`）即时退出并返回取景对焦；
- 临时移除不稳定的实验性高码率视频档位（FHD 码率提升与 4K 码率控制）；
- 界面名称统一保留 `OpenGate`，减少取景状态条重复重绘；
- S9 菜单 Beta 版通过 UI 任务串行化直接调用相机原厂中文字库（配合内存字形缓存，无需外置字体文件），接管 40 项原厂二级设置界面，修复冷开机进出「照片格调」触发重启的问题，并通过批量刷新提升过渡流畅度。

### 安装器与实机验收
- **持久化 Flash 全流程闭环（`flash-key` → 1.51 → 1.52 → 1.53 恢复官方）已由维护者在 DC-G100D 原厂 V1.5 实机上完成端到端验收。**
- 将 `flash-key` 升级为两轮分批断点续传（`16 + 16` 半字，每轮 ≤20 条 USB 命令），与 RAM 路线保持同等安全预算。
- 为 `flash-card` 增加 Git LFS 占位文件防呆提示，并将三份 Flash 签名包改为首选通过 GitHub Release 附件 `flash-assets-v1.5.zip` 分发（17/17 离线安装器测试通过）。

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
