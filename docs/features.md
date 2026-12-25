# NOVA features in detail

**English** · [简体中文](#zh-cn)


[Home](../README.md) · **Features** · [First-time installation](installation-first-time.md) · [Using NOVA](using-nova.md) · [Troubleshooting](troubleshooting.md)

NOVA on G100D V0.913 Preview ports the upstream NOVA interface and colour work to the Panasonic DC-G100D (in both
**Standard** and optional **S9 Menu Beta** editions). The V0.913 Preview core application and active features listed
below have been verified on the target camera by the maintainer (with **LiveND (Live Composite)** clearly marked
**Beta**). Screenshots below are 960×640 simulator captures of the
classic NOVA UI; the 75% battery reading is a fixed simulator sample.

## Contents

1. [Screens](#screens)
2. [Look library and film rendering](#look-library-and-film-rendering)
3. [Tone tuner and colour mixer](#tone-tuner-and-colour-mixer)
4. [Live LUT](#live-lut)
5. [JPEG grain](#jpeg-grain)
6. [Overlays and framing](#overlays-and-framing)
7. [Interface and input](#interface-and-input)
8. [Battery](#battery)
9. [Video](#video)
10. [Tools, About and persistence](#tools-about-and-persistence)
11. [Evidence](#evidence)

## Screens

| Screen | Details |
|---|---|
| ![Home with a loaded film and battery](images/screens/06-home-loaded.png) | **Home.** Active film, Live LUT state and five battery bars sit on the large touch tiles. |
| ![Film shelf with camera styles](images/screens/02-std.png) | **Film shelf.** Grouped film and cinema looks use the original NOVA carousel. |
| ![Film details with tone curve](images/screens/03-detail.png) | **Film details.** PLAY on the shelf opens curve, description and style information. |
| ![Loaded film confirmation](images/screens/04-loaded.png) | **Applied feedback.** V0.912 refines the loaded prompt and layout. |
| ![Live LUT base choices](images/screens/07-lut-base.png) | **Live LUT input base.** Camera-style and V-Log L input choices. |
| ![Live LUT notice](images/screens/08-lut-notice.png) | **Input-base help.** Explains what the chosen base means for a card LUT. |
| ![Live LUT wraps to last row](images/screens/09-lut-last.png) | **List wrap.** Up on the first row jumps to the last LUT row. |
| ![Video page](images/screens/11-video.png) | **Video.** Limit, bitrate, Open Gate and Synchro Scan controls. |
| ![Reset confirmation](images/screens/12-reset.png) | **Reset confirmation.** Review before resetting NOVA settings. |

## Look library and film rendering

The **Look** library is driven by NOVA's film database and rendered with the ported upstream UI core on G100D's
960×640 LCD. Films are grouped in the library with canister/colour cues, names, descriptions and live tone curves. The
Look page supplies:

- **Look:** open the grouped library. Choosing a look applies its film rendering; `No look` returns the camera's own
  curves and colour.
- **Live LUT:** separate 3D colour-table stage, described below.
- **Strength:** 0–100% in 10% steps. Zero blends toward neutral; 100% applies the full film response. The selected
  strength is saved.
- **Film variant:** canonical or alternate scans of the same stock where the collection provides them (0–4 selection in
  the UI; films with one scan report that fact).
- **Film WB:** enable each film's characteristic white-balance shift before its colour table, including warm golden
  Gold 200 or cool tungsten CineStill 800T character.
- **WB warmth / WB tint:** manual amber↔blue and green↔magenta adjustments, each −12…+12, layered with Film WB before
  the final rendering.

**My looks** at the bottom of the shelf can load up to **12 card-defined `LOOKnn.GXL` looks**, using upstream card-look
data (`LOOK01.GXL`…`LOOK12.GXL`). They appear as additional selectable looks with the same strength and curve UI.

The optional `NOVALUTS.BIN` resource pack provides **326 film LUT records**; two built-in V-Log entries are available
without it. The pack is verified in [`dist/SHA256SUMS.txt`](../dist/SHA256SUMS.txt). Film rendering, Film WB, variants,
strength, tone/mixer reset and the 25 monochrome styles at 0/50/100% are covered by PC regression and the V0.912
application has passed camera testing, including full-size JPEG output.

## Tone tuner and colour mixer

### Tone tuner

Six integer controls plus a live curve comparing the response with the camera baseline:

| Control | Range | Effect |
|---|---|---|
| Contrast | −50…+50, step 5 | S-curve around middle grey |
| Shadows | −50…+50, step 5 | Open or deepen dark tones |
| Highlights | −50…+50, step 5 | Brighten or hold back bright tones |
| Midtones | −50…+50, step 5 | Overall midtone brightness without shifting black/white endpoints |
| Black level | 0…30%, step 1 | Raise darkest output for matte/film-base look or video pedestal |
| White level | 0…30%, step 1 | Lower brightest output |

The tuner works on top of any style/look and can drive DISP/touch Peek while adjusting.

### Colour mixer

Eight independent colour bands: **Reds, Oranges / skin, Yellows, Greens, Cyans, Blues, Violets, Magentas**.

- **Saturation per band:** −100…+100%, step 5%, with bar visualisation.
- **Hue per band:** −24…+24, step 1, shifting that band toward its neighbours.
- A combined mixer panel shows colour swatches, saturation bars, hue offsets and the currently selected band.

Tone, mixer, film and Live LUT compose in the camera's output pipeline. Their PC regression includes six tone controls
across four scene types, reset, packed Y/C output flags and Film WB 19/96-style response.

## Live LUT

Live LUT is NOVA's 9×9×9 colour-table pipeline applied live to the viewfinder, photos and video.

- **Library:** `No LUT`, optional pack films, built-in V-Log entries, custom `LUTnn.GX3` files and short-name `.CUB` files
  under the card's `LUTS` folder are grouped for navigation. V0.912 wraps from the first row Up to the last row.
- **Preview and apply:** SET loads the chosen table into the camera's colour stage; Live LUT preview lets you evaluate a
  table before committing. The last row/step behaviour and persistence fields are covered by PC regression.
- **Input base:** card LUTs can use the normal camera-style base or **V-Log L** base. The base is selectable per card LUT
  and saved with its settings. Built-in V-Log companion tables load with supported V-Log looks.
- **Opacity:** global Live LUT opacity is session-shared, starts at 100%, and is not written to `NOVA.CFG`, matching
  upstream behaviour.
- **Formats:** 17³ and 33³ CUBE conversion are supported and tested; the current 34,560-byte camera work area rejects
  65³, which needs 53,736 bytes under the upstream formula. In-camera CUB support uses 8.3 `.CUB` names; `.GX3` is the
  native compact card format. Six-bit LUT nodes are colour-table precision, not sensor bit depth.
- **Composition:** Film WB/manual WB, tone, saturation mixer and Live LUT can be combined; zero strength is neutral and
  the packed table serial is used for hardware updates. The simulator can preview the bundled pack with `NOVA_LUT_PACK`.

## JPEG grain

V0.912 exposes **Grain (photos)** in Looks → Fine-tune → Grain and texture:

| Setting | Behaviour |
|---|---|
| Film default | Uses the current film's recommended default; Off when the film defines none |
| Off | No NOVA grain request |
| Low / Standard / High | Requests the corresponding stock native grain strength |

NOVA asks the G100D's original grain stage for the effect on eligible still-image JPEG development requests. The native
pipeline keeps ownership of processing, encoding and saving. When an original effect is already present, the camera is
recording, heartbeat is unavailable or the request is incomplete, the stock request is left unchanged.

- The setting is stored in `NOVA.CFG`. After a fresh application start, loading a film or changing the grain control
  activates the saved selection for that session.
- All enabled native grain levels have been confirmed on hardware, and the V0.912 menu placement, saving and activation
  path are included in the accepted application test.
- RAW data, movies and full-screen live-view grain are not part of this feature. JPEG-only scope is intentional.
- Earlier lab diagnostics (request counters etc.) were removed in the Preview UI. Offline coverage includes a
  1,024-request matrix, 36 parameter transfers and 12 native-task executions including 5184×3888 cases; the Windows
  regression checks the grain model and film defaults.

## Overlays and framing

The **Overlays** page draws composition guides on live view without baking them into the photo.

- **Frame guide:** Off, **2.39:1, 2:1, 1.85:1, 16:9, 4:3, 1:1, 4:5, 9:16**.
- **Outside the frame:** Off, **20%, 40%, 60%, 80%, Black**. Darkens the area outside the selected guide.
- **Safe area:** Off, **90% action-safe**, **80% title-safe**, drawn inside the picture.

Guide geometry, dimming levels, native OSD preservation and 27 guide/safe-area combinations are covered by regression.
The overlay state is combined with the live-view HUD/status chip.

## Interface and input

### Interface settings

| Setting | Choices / behaviour |
|---|---|
| Language | Simplified Chinese / English, switched immediately |
| Accent colour | Lumix yellow, Leica red, Teal, Mono |
| Open NOVA with | Hold MENU, Hold DISP. (default) or Hold Fn1 |
| Status chip in live view | Show/hide the active look/Synchro Scan status chip while shooting |
| Start-up indicator | Off or Screen; shows NOVA start progress then ready and fades automatically |
| Touch control | Enabled by default; tap rows, drag to scroll, swipe from left edge to go back |

The entry shortcut is a long press of about 550 ms; a short press keeps its normal camera function. In the optional
**S9 Menu Beta** (`beta` branch), short-pressing `MENU` opens the Lumix S9-style Chinese unified menu rendered directly
with the camera's own stock Chinese font and an in-RAM glyph cache (no external font file needed), while holding the
configured shortcut still opens classic NOVA. Half-pressing the shutter (`S1`) from any NOVA screen immediately exits
NOVA and returns to live view for autofocus.

### Touch and hardware keys

Touch and hardware keys feed the same NOVA menu conditions through separate 16-slot queues, with key repeat and
render-time spring compensation for responsive motion. Arm tests cover MENU/DISP./Fn1 long press, release and
pass-through; the PC and camera tests cover actual navigation, apply/back, paged lists and Peek.

- **PLAY** on the film shelf opens film details; **PLAY** at home closes NOVA and returns to stock.
- **DISP. or touch Peek** is contextual: Look apply/strength/variant, engine/WB adjustments and integer
  tone/mixer controls can preview live. In Video only Frequency can peek while Synchro Scan is enabled. Other items
  leave the normal camera view untouched.
- Closing the menu restores stock overlays/framebuffer state; the runtime heartbeat watchdog hands inputs back to the
  camera if the background task stops responding.

## Battery

The battery indicator sits beside the stock battery icon and shows five meaningful readings: **100%, 75%, 50%, 20%,
5%**. These are produced by the stock G100D reporting chain (ADC/cache calibration and averaging) mapped to the five
levels; codes such as 200 are special states without percentage meaning. The simulator fixes 75% for screenshots. No
continuous 1% fuel-gauge source is used by this port.

## Video

The V0.912 **Video** page provides the following active controls (all verified on camera by the maintainer):

### Recording-time limit

**Remove 10m / 29:59 limit** removes the stock 4K 10-minute and FHD 29:59 recording limits in RAM so the camera can show
and use the remaining card capacity. Turning it off restores the stock limits. The setting is saved in NOVA.CFG; while
recording the change is refused. Its four postboot2 patch sites are host-verified against the stock image.

### FHD and 4K bitrate *(temporarily removed in V0.91)*

| Control | Status in V0.91 |
|---|---|
| FHD bitrate boost (Stock / 50 / 100 Mbps) | Temporarily removed while high-bitrate stop-recording stability is investigated |
| 4K bitrate (Stock / 125 / 150 Mbps) | Temporarily removed while high-bitrate stop-recording stability is investigated |

### Open Gate

`Open gate`: **Off / 4:3 OpenGate**. In Open Gate the camera uses an oversampled 4:3 window for **4K 24p, 25p and
30p**:

- sensor readout window **3968×2976** (IMX272 high-resolution 4:3 readout mode);
- output **3328×2496**, **MP4 with AAC audio**;
- correct 4:3 capture window, ISP geometry, YUV allocator and encoder tables;
- after toggling, switch through playback once (or half-press the shutter to return to live view) so sensor/ISP
  reinitialize.

Open Gate capture, zero-stretch/zero-green-edge output and in-camera playback were exercised on the camera and are part
of the accepted video scope.

### Synchro Scan and Frequency

- **Synchro Scan (0.1Hz)** toggle enables fine shutter-frequency adjustment in video M/S exposure. It converts the
  requested frequency to exposure line timing through the G100D timing hook.
- **Frequency** is adjustable from **24.0 to 1000.0 Hz in 0.1 Hz steps** (stored ×100). It updates the live timing when
  Synchro Scan is active and rolls back to the saved value if tuning fails.
- The toggle cannot be changed while recording; Frequency edits are rejected during recording or rolled back.
- Allows DISP/touch preview of Frequency only when Synchro Scan is enabled. The setting can be saved and restored
  at boot; the status chip shows Synchro Scan/active film when enabled.

## Tools, About and persistence

- **3rd-party lens EFC (`Tools → 3rd-party lens EFC`, hardware-verified):** unlocks Electronic Front Curtain (`EFC`)
  shutter (including `AUTO` EFC ≤ 1/500 s / ESHTR above) for 3rd-party electronic M43 lenses that Panasonic's stock V1.5
  firmware locks to `ESHTR` only. Immediately refreshes the camera's Shutter Type menu on toggle and reverts cleanly
  when turned off.
- **LiveND (Live Composite) *(Beta)* (`Tools → LiveND (Live Composite)`):** computational in-camera ND filter
  (`Off`, `Unlimited`, `ND4 (4f)`, `ND8 (8f)`, `ND16 (16f)`, `ND32 (32f)`, `ND64 (64f)`). Hooks G100D's native Live View
  Composite 12-bit packed RAW merge workers (`10 px / 16 B`) to replace lighten-only (`max`) stacking with an unbiased
  Q16 running average + stochastic rounding. Exposure stays constant while moving water, clouds, or traffic average into
  smooth long-exposure blur, saved natively as **12-bit RAW (RW2) + JPEG**.
  - *Usage*: enable LiveND in *Tools* → switch mode dial to **M** → open **Photo → Live View Composite** (directly
    reachable in both stock menu and S9 Menu) → set normal single-frame exposure on a tripod → press **Start** → press
    shutter (auto-stops at target ND count, or press shutter again to finish early).
  - *Beta caveats*: requires **M** mode and a tripod (no handheld alignment), follows Live View Composite's single-frame
    shutter range, and should be turned `Off` before shooting stock lighten-only star trails / fireworks.
- **NOVA settings / Tools:** reports save state (`Saved` or `Up to date`) and provides **Reset NOVA settings** with a
  confirmation dialog. Reset returns look, colour, tone, interface and video settings to defaults and schedules them to
  be written after closing NOVA.
- **Automatic settings:** `NOVA.CFG` and verified fallback `NOVA.NEW` store the v2 key/value text with FNV integrity.
  Saves occur about four seconds after the last change while idle; menu-open, recording, invalid framebuffer or active
  input defers saving. Each attempt writes NEW, checks length/read-back, then updates CFG; failures back off and retry.
  On reload a valid CFG is preferred, a damaged CFG falls back to a valid NEW, and invalid/missing files use defaults.
- **About:** NOVA version, camera model `DC-G100D`, firmware `V1.5`, real shutter count and power-on count, port by
  SodaPromise, based on NOVA by frxncyyy.
- **Startup/crash protection:** the boot indicator reports starting/ready; `NOVA.RUN` carries `starting`/`ready`/
  `skipped`/`failed` so a repeated failed start skips NOVA once instead of looping. The runtime watchdog and original-byte
  checks are described in [developer docs](../developer/docs/STARTUP.md).

## Evidence

The maintainer has verified the **V0.913 Preview** core application (Standard `279,828 B`, SHA-256
`a689e068c0a1e47ecc652f3f73fb3ff74b8e9e075cfb370d28bfb1e730b580a2`; S9 Menu Beta `360,316 B`, SHA-256
`2d590d936378f6a73a91f26a5a47e3a2979f640c902d93de1e65a4f490645544`), **3rd-party lens EFC unlock**, and the **full
Persistent Flash closed-loop workflow** on real DC-G100D V1.5 hardware. **LiveND (Beta)** and the newly wired **48 S9
Menu native items** (176/176 total) are verified by full ARM Cortex-A7 Unicorn end-to-end tests alongside Windows
regression and 17/17 installer tests; see [developer/TESTPLAN.md](../developer/TESTPLAN.md).

---

<a id="zh-cn"></a>
# NOVA 功能详解

[首页](../README.md) · **功能** · [首次安装](installation-first-time.md) · [使用 NOVA](using-nova.md) · [故障排查](troubleshooting.md)

G100D 上的 NOVA V0.913 Preview 将上游 NOVA 界面与色彩工作移植到 Panasonic DC-G100D（提供**标准版**与 **S9 菜单 Beta 版**）。核心应用与以下主要功能（含**副厂镜头电子前帘解锁**）已由项目维护者在目标相机上完成实机验证；**LiveND（实时合成）** 与 S9 菜单新补齐的 48 项原厂入口已完成全量 ARM Unicorn 离线端到端验证，以 **Beta** 形态发布。这些截图由模拟器捕获的 960×640 画面；75% 电池读数是模拟器的固定样本。

<a id="contents"></a>
## 目录

1. [各界面](#screens)
2. [风格库与胶片渲染](#look-library-and-film-rendering)
3. [色调调校器与色彩混合器](#tone-tuner-and-colour-mixer)
4. [实时 LUT](#live-lut)
5. [JPEG 颗粒](#jpeg-grain)
6. [叠加层与取景构图](#overlays-and-framing)
7. [界面与输入](#interface-and-input)
8. [电池](#battery)
9. [视频](#video)
10. [工具、关于与持久化](#tools-about-and-persistence)
11. [验收证据](#evidence)

<a id="screens"></a>
## 各界面

| 界面 | 说明 |
|---|---|
| ![已加载胶片并显示电池的主界面](images/screens/06-home-loaded.png) | **Home.** 当前胶片、Live LUT 状态和五格电池指示位于大型触控磁贴上。 |
| ![带相机风格选项的胶片架](images/screens/02-std.png) | **Film shelf.** 分组排列的胶片与电影风格使用原版 NOVA 轮播。 |
| ![带色调曲线的胶片详情](images/screens/03-detail.png) | **Film details.** 在胶片架上按 PLAY 可打开曲线、描述与风格信息。 |
| ![已加载胶片的确认提示](images/screens/04-loaded.png) | **Applied feedback.** V0.912 改进了加载提示与布局。 |
| ![Live LUT 输入基础选项](images/screens/07-lut-base.png) | **Live LUT input base.** 相机风格与 V-Log L 输入选项。 |
| ![Live LUT 提示](images/screens/08-lut-notice.png) | **Input-base help.** 解释所选输入基础对存储卡 LUT 的含义。 |
| ![Live LUT 回绕到最后一行](images/screens/09-lut-last.png) | **List wrap.** 在第一行按 Up 会跳转到最后一行 LUT。 |
| ![Video 页面](images/screens/11-video.png) | **Video.** 录制时限、比特率、Open Gate 与 Synchro Scan 控件。 |
| ![重置确认](images/screens/12-reset.png) | **Reset confirmation.** 重置 NOVA 设置前先复核。 |

<a id="look-library-and-film-rendering"></a>
## 风格库与胶片渲染

**Look** 风格库由 NOVA 的胶片数据库驱动，并使用移植的上游 UI 核心在 G100D 的 960×640 LCD 上渲染。库中的胶片以胶卷筒/色彩提示、名称、描述及实时色调曲线分组。Look 页面提供：

- **Look:** 打开分组风格库。选择一种风格会应用其胶片渲染；`No look` 会恢复相机自身的曲线与色彩。
- **Live LUT:** 独立的 3D 色彩表阶段，详见下文。
- **Strength:** 0–100%，以 10% 为步进。设为 0 时会向中性混合；100% 会应用完整胶片响应。所选强度会被保存。
- **Film variant:** 在合集提供多个版本时，可选用同一胶卷的标准扫描版本或备选扫描版本（UI 中可选 0–4；只有一种扫描版本的胶片会明确说明这一点）。
- **Film WB:** 在色彩表之前启用每款胶片特有的白平衡偏移，包括暖金色的 Gold 200 或冷调钨丝灯般的 CineStill 800T 特征。
- **WB warmth / WB tint:** 分别手动进行琥珀色↔蓝色与绿色↔品红色调整，各自范围为 −12…+12，位于最终渲染之前，与 Film WB 叠加。

胶片架底部的 **My looks** 最多可加载 **12 种由存储卡定义的 `LOOKnn.GXL` 风格**，使用上游的卡内风格数据（`LOOK01.GXL`…`LOOK12.GXL`）。它们会作为额外的可选风格出现，并使用相同的强度与曲线 UI。

可选的 `NOVALUTS.BIN` 资源包提供 **326 条胶片 LUT 记录**；即使不加载该包，也有两条内置 V-Log 条目可用。该资源包已在 [`dist/SHA256SUMS.txt`](../dist/SHA256SUMS.txt) 中校验。胶片渲染、Film WB、变体、强度、色调/混合器重置，以及 25 种单色风格在 0/50/100% 下的表现，均由 PC 回归测试覆盖；V0.912 应用也已通过相机测试，包括全尺寸 JPEG 输出。

<a id="tone-tuner-and-colour-mixer"></a>
## 色调调校器与色彩混合器

### 色调调校器

六个整数控件，另配一条将响应与相机基准进行比较的实时曲线：

| 控件 | 范围 | 效果 |
|---|---|---|
| Contrast | −50…+50，步进 5 | 围绕中灰的 S 曲线 |
| Shadows | −50…+50，步进 5 | 提亮或加深暗部色调 |
| Highlights | −50…+50，步进 5 | 提亮或抑制明亮色调 |
| Midtones | −50…+50，步进 5 | 调整整体中间调亮度，不移动黑场/白场端点 |
| Black level | 0…30%，步进 1 | 提高最暗输出，以营造哑光/片基观感或视频黑位底座 |
| White level | 0…30%，步进 1 | 降低最亮输出 |

调校器可叠加在任何风格/外观之上，并可在调整过程中驱动 DISP/触摸 Peek。

### 色彩混合器

八个独立色带：**Reds, Oranges / skin, Yellows, Greens, Cyans, Blues, Violets, Magentas**。

- **Saturation per band:** −100…+100%，步进 5%，并带条形图可视化。
- **Hue per band:** −24…+24，步进 1，将该色带朝相邻色带偏移。
- 一个组合混合器面板会显示色样、饱和度条、色相偏移量以及当前选中的色带。

色调、混合器、胶片和 Live LUT 在相机输出管线中叠加组合。其 PC 回归测试涵盖四类场景下的六项色调控制、重置、打包的 Y/C 输出标志，以及 Film WB 的 19/96 风格响应。

<a id="live-lut"></a>
## 实时 LUT

Live LUT 是 NOVA 的 9×9×9 色彩表管线，实时应用于取景器、照片和视频。

- **Library:** `No LUT`、可选资源包中的胶片、内置 V-Log 条目、自定义 `LUTnn.GX3` 文件，以及存储卡 `LUTS` 文件夹中的短文件名 `.CUB` 文件，均分组以便导航。V0.912 在第一行按 Up 可回绕至最后一行。
- **Preview and apply:** SET 将所选色彩表载入相机的色彩阶段；Live LUT 预览让你在确认提交之前评估色彩表。最后一行/最后一步行为及持久化字段由 PC 回归测试覆盖。
- **Input base:** 存储卡 LUT 可使用普通的相机风格基础或 **V-Log L** 基础。输入基础可按每个存储卡 LUT 单独选择，并与其设置一同保存。内置的 V-Log 配套表会随受支持的 V-Log 外观一起加载。
- **Opacity:** 全局 Live LUT 不透明度在会话内共享，起始为 100%，且不会被写入 `NOVA.CFG`，与上游行为一致。
- **Formats:** 支持并已测试 17³ 与 33³ CUBE 转换；当前 34,560 字节的相机工作区会驳回 65³，因为按上游公式它需要 53,736 字节。机内 CUB 支持使用 8.3 格式的 `.CUB` 文件名；`.GX3` 是原生紧凑的存储卡格式。六位 LUT 节点是色彩表精度，并非传感器位深。
- **Composition:** Film WB/手动 WB、色调、饱和度混合器和 Live LUT 可以组合；强度为零时为中性，硬件更新使用打包后的表序列号。模拟器可通过 `NOVA_LUT_PACK` 预览随附资源包。

<a id="jpeg-grain"></a>
## JPEG 颗粒

V0.912 在 Looks → Fine-tune → Grain and texture 中提供 **Grain (photos)**：

| 设置 | 行为 |
|---|---|
| Film default | 使用当前胶片的推荐默认值；胶片未定义默认值时为 Off |
| Off | 不发出 NOVA 颗粒请求 |
| Low / Standard / High | 请求对应胶卷的原生颗粒强度 |

NOVA 会在符合条件的静态图像 JPEG 显影请求中，向 G100D 的原始颗粒阶段请求该效果。原生管线仍负责处理、编码和保存。当已有原生效果、相机正在录制、心跳不可用或请求不完整时，原厂请求保持不变。

- 该设置保存在 `NOVA.CFG` 中。应用全新启动后，加载胶片或更改颗粒控件会为当前会话激活已保存的选择。
- 所有已启用的原生颗粒级别均已在硬件上确认；V0.912 的菜单位置、保存和激活路径也包含在已验收的应用测试中。
- RAW 数据、影片和全屏实时取景颗粒不属于此功能。仅限 JPEG 是有意设定的范围。
- 较早的实验室诊断信息（请求计数器等）已在 Preview UI 中移除。离线覆盖包括 1,024 次请求的矩阵、36 次参数传输和 12 次原生任务执行（其中包含 5184×3888 用例）；Windows 回归测试则检查颗粒模型和胶片默认值。

<a id="overlays-and-framing"></a>
## 叠加层与取景构图

**Overlays** 页面在实时取景上绘制构图参考线，不会将其烘焙进照片。

- **Frame guide：** Off, **2.39:1, 2:1, 1.85:1, 16:9, 4:3, 1:1, 4:5, 9:16**。
- **Outside the frame：** Off, **20%, 40%, 60%, 80%, Black**。压暗所选参考线之外的区域。
- **Safe area：** Off, **90% action-safe**, **80% title-safe**，绘制在画面内部。

参考线几何、压暗级别、原厂 OSD 保留以及 27 种参考线/安全区域组合均由回归测试覆盖。叠加层状态与实时取景的 HUD/状态标签合并显示。

<a id="interface-and-input"></a>
## 界面与输入

### 界面设置

| 设置 | 选项 / 行为 |
|---|---|
| Language | Simplified Chinese / English，立即切换 |
| Accent colour | Lumix yellow, Leica red, Teal, Mono |
| Open NOVA with | Hold MENU, Hold DISP.（默认）或 Hold Fn1 |
| Status chip in live view | 拍摄时显示/隐藏当前 look/Synchro Scan 状态标签 |
| Start-up indicator | Off 或 Screen；显示 NOVA 启动进度，随后显示就绪并自动淡出 |
| Touch control | 默认启用；点按行、拖动滚动、从左侧边缘滑动返回 |

经典 NOVA 的进入方式是约 550 ms 的长按，短按保留原厂按键功能。在可选的 **S9 菜单 Beta 版（`beta` 分支）**中，短按 `MENU` 直接呼出 Lumix S9 风格中文统一菜单（通过相机原厂中文字库配合内存字形缓存渲染，无需外置字体文件），长按自定义快捷键仍呼出经典 NOVA。在任意 NOVA 界面下**半按快门（`S1`）**都会立即退出 NOVA 回到取景对焦。

### 触控与硬件按键

触控和硬件按键通过各自独立的 16 槽位队列，为相同的 NOVA 菜单条件提供输入；按键重复与渲染期弹簧补偿带来灵敏的响应。Arm 测试覆盖 MENU/DISP./Fn1 的长按、释放与透传；PC 和相机测试覆盖实际导航、应用/返回、分页列表和 Peek。

- 在胶片架上按 **PLAY** 会打开胶片详情；在 Home 界面按 **PLAY** 会关闭 NOVA 并返回原厂界面。
- **DISP. 或触摸 Peek** 按情境生效：Look 的应用/强度/变体、引擎/WB 调整，以及整数色调/混合器控件均可实时预览。在 Video 中，仅当 Synchro Scan 启用时，Frequency 才可 Peek。其他项目会保持正常相机视图不变。
- 关闭菜单会恢复原厂叠加层/帧缓冲状态；如果后台任务停止响应，运行时心跳看门狗会把输入交还给相机。

<a id="battery"></a>
## 电池

电池指示器位于原厂电池图标旁，显示五档有实际意义的读数：**100%, 75%, 50%, 20%, 5%**。这些读数由原厂 G100D 报告链（ADC/缓存校准与平均）产生，并映射到五个等级；像 200 这样的代码表示没有百分比含义的特殊状态。模拟器为截图固定显示 75%。此移植版本不使用连续的 1% 电量计读数源。

<a id="video"></a>
## 视频

V0.912 的 **Video** 页面提供以下已启用控件（均已由维护者在相机上实机验证）：

### 录制时限

**Remove 10m / 29:59 limit** 会在 RAM 中移除原厂的 4K 10 分钟与 FHD 29:59 录制时限，使相机能够显示并利用剩余存储卡容量。将其关闭会恢复原厂限制。该设置保存在 `NOVA.CFG` 中；录制期间不接受更改。它的四个 postboot2 补丁位点已对照原厂镜像完成主机端验证。

### FHD 与 4K 比特率 *（V0.912 临时移除）*

| 控件 | V0.912 状态 |
|---|---|
| FHD 码率提升（原厂 / 50 / 100 Mbps） | 临时移除，待进一步排查高码率停录稳定性后再恢复 |
| 4K 码率控制（原厂 / 125 / 150 Mbps） | 临时移除，待进一步排查高码率停录稳定性后再恢复 |

### Open Gate

`Open gate`：**Off / 4:3 OpenGate**。在 Open Gate 下，相机为 **4K 24p、25p 和 30p** 使用过采样的 4:3 窗口：

- 传感器读出窗口 **3968×2976**（IMX272 高分辨率 4:3 读出模式）；
- 输出 **3328×2496**，**带 AAC 音频的 MP4**；
- 正确的 4:3 捕获窗口、ISP 几何、YUV 分配器及编码器表；
- 切换后，请先切到回放再切回一次（或半按快门返回实时取景），使传感器/ISP 重新初始化。

Open Gate 捕获、零拉伸/零绿边输出和机内回放均已在相机上实际测试，属于已验收的视频范围。

### Synchro Scan 与 Frequency

- **Synchro Scan (0.1Hz)** 开关启用视频 M/S 曝光中的快门频率微调。它通过 G100D 时序钩子将请求的频率换算为曝光行时序。
- **Frequency** 可在 **24.0 至 1000.0 Hz** 范围内以 **0.1 Hz 步进**调整（以 ×100 存储）。启用 Synchro Scan 时，它会更新实时时序；如果调谐失败，则回滚到已保存值。
- 录制期间禁止更改该开关；录制期间对 Frequency 的编辑会被驳回或回滚。
- 仅在 Synchro Scan 启用时，才允许对 Frequency 进行 DISP/触摸预览。该设置可在启动时保存并恢复；启用后，状态标签会显示 Synchro Scan/当前胶片。

<a id="tools-about-and-persistence"></a>
## 工具、关于与持久化

- **副厂镜头电子前帘（`工具 → 副厂镜头电子前帘`，已实机验证）：** 解锁带电子触点的副厂 M43 镜头在 G100D 上的**电子前帘快门（`EFC`）**（含 `AUTO` 下 ≤ 1/500 s 自动 EFC、高于 1/500 s 自动 ESHTR）。开关即时刷新原厂「快门类型」菜单，关闭即无痕恢复原厂限制。
- **LiveND (实时合成) *（Beta 实验功能）*（`工具 → LiveND (实时合成)`）：** 机内计算模拟减光镜，提供 `关 / 不限 / ND4 (4帧) / ND8 (8帧) / ND16 (16帧) / ND32 (32帧) / ND64 (64帧)`。通过劫持原厂「实时视图合成」的 12-bit 打包 RAW 合成工作函数（10 像素 / 16 字节），将原本的“只取更亮（`max`）”替换为 Q16 无偏滑动平均 + 随机舍入，使画面亮度始终保持单帧曝光水平、同时将水流/云层/车流平滑拉丝，原生输出 **真 12-bit RAW（RW2）+ JPEG**。
  - *用法*：在「工具」页打开 LiveND 并选定档位 → 切到 **M 档**并架好三脚架 → 进入原厂或 S9 菜单的 **`照片 → 实时视图合成`** → 设好单帧正常曝光快门 → 点 **开始** → 按快门拍摄（到目标帧数自动停拍保存，也可随时再按快门提前结束）。
  - *Beta 注意事项*：仅限 **M 档**与实时视图合成支持的单帧快门范围，不支持手持机内对齐，强烈建议使用三脚架；要拍原厂“变亮叠加”星轨/烟花时请先关闭 LiveND。
- **NOVA settings / Tools：** 报告保存状态（`Saved` 或 `Up to date`），并提供带确认对话框的 **Reset NOVA settings**。重置会将外观、色彩、色调、界面与视频设置恢复为默认值，并安排它们在关闭 NOVA 后写入。
- **Automatic settings：** `NOVA.CFG` 与经过校验的回退文件 `NOVA.NEW` 存储带 FNV 完整性校验的 v2 键/值文本。空闲状态下，保存会在最后一次更改约四秒后执行；菜单打开、正在录制、帧缓冲无效或存在活跃输入时，保存会推迟。每次尝试先写入 NEW，检查长度/回读，然后更新 CFG；失败会退避并重试。重新加载时优先采用有效的 CFG，损坏的 CFG 会回退到有效的 NEW，而无效或缺失的文件则使用默认值。
- **About：** NOVA 版本、相机型号 `DC-G100D`、固件 `V1.5`、真实快门计数与开机计数；移植：SodaPromise；基于 frxncyyy 的 NOVA。
- **Startup/crash protection：** 启动指示器报告 starting/ready；`NOVA.RUN` 携带 `starting`/`ready`/`skipped`/`failed`，使启动重复失败时跳过 NOVA 一次，避免陷入循环。运行时看门狗和原始字节检查参见 [开发者文档](../developer/docs/STARTUP.md)。

<a id="evidence"></a>
## 验收证据

维护者已在 DC-G100D V1.5 实机上完成 **V0.913 Preview** 核心应用（标准版 `279,828 B`，SHA-256 `a689e068c0a1e47ecc652f3f73fb3ff74b8e9e075cfb370d28bfb1e730b580a2`；S9 菜单 Beta 版 `360,316 B`，SHA-256 `2d590d936378f6a73a91f26a5a47e3a2979f640c902d93de1e65a4f490645544`）、**副厂镜头电子前帘解锁** 以及**持久化 Flash 全流程闭环**的实机验收；**LiveND（Beta）** 与 S9 菜单全部 176/176 项原厂路由均已通过全量 ARM Cortex-A7 Unicorn 端到端测试、Windows 回归测试、ARM 布局检查与 17/17 安装器离线测试；参见 [developer/TESTPLAN.md](../developer/TESTPLAN.md)。

