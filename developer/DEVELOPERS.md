# NOVA for developers

**English** · [简体中文](#zh-cn)


Welcome, tinkerer. This page explains how the G100D port is put together, how to build and simulate it on a PC, how to
run the offline checks and where the installer and camera-validation material lives.

> NOVA on G100D runs code inside a camera. Keep the port's rules: **check original bytes before every patch, prefer
> refusing over guessing, never write Flash from the application, and keep a documented route back to stock.** The
> v0.908 application is hardware-tested by the maintainer. The new host RAM/Flash installers pass offline tests and
> are undergoing hardware acceptance as this exact release package.

---

## Contents

**Installer:** see [INSTALLER.md](INSTALLER.md) for the two installation routes, protocol, binary invariants and signing
asset handling. **Hardware tests:** [TESTPLAN.md](TESTPLAN.md). **Publishing:** [`tools/release/RELEASING.md`](../tools/release/RELEASING.md).

1. [Repository map](#1-repository-map)
2. [Requirements](#2-requirements)
3. [Building the application](#3-building-the-application)
4. [The PC simulator](#4-the-pc-simulator)
5. [Architecture](#5-architecture)
6. [Tests](#6-tests)
7. [Card data files](#7-card-data-files)
8. [Releases and installer assets](#8-releases-and-installer-assets)
9. [Licences and bundled data](#9-licences-and-bundled-data)
10. [What is not in this repository](#10-what-is-not-in-this-repository)

---

## 1. Repository map

```text
docs/                       user guide, screenshots, logo
  installation-first-time.md  choose RAM or Flash and prepare a stock V1.5 camera
  ram-mode.md                 temporary RAM route reference
  flash-mode.md               persistent Flash route and recovery boundary
  features.md, using-nova.md, troubleshooting.md
developer/
  src/                      G100D entry assembly, linker script, platform layer, headers, build_app.py
  simulator/                Windows simulator, build_sim.py, font generator, generated UI bridge, tests
  docs/                     startup, imaging, battery and JPEG-grain research notes
  licenses/                 upstream Barlow OFL and t3mujinpack licence/source notices redistributed with data
  DEVELOPERS.md             this page
  INSTALLER.md              installer internals and safety invariants
  TESTPLAN.md               hardware-confirmed v0.908 scope, offline evidence and installer acceptance matrix
installer/                  Windows host CLI, USB transport, pinned RAM image, tests, signed Flash assets
  flash_assets/             key / loader / restore containers (Git LFS or Release attachments)
tools/release/              CHANGELOG.md and RELEASING.md maintainer checklist
dist/                       verified prebuilt G100DLDR.BIN and optional NOVALUTS.BIN
```

Upstream NOVA is a separate project. Its `developer/src` tree is a **build input** for this port. The public repository
does not vendor that whole upstream tree; keep a separate checkout at the path passed to the build scripts.

## 2. Requirements

| For | You need |
|---|---|
| Building the camera application | ARM GNU Toolchain 10.2.1 (`arm-none-eabi-gcc`, `objcopy`, `nm`, `size`) on PATH; Python 3.10+ with Pillow; a font source for generated Chinese glyphs |
| Building/running the Windows simulator | 64-bit MinGW-w64 GCC (8.1 was used for the accepted candidate), Python 3.10+ with Tkinter and Pillow |
| Running the RAM/Flash host installer | Windows x64, Python 3.12 x64, `installer/requirements.txt`: PyUSB 1.3.1, libusb-package 1.0.30.1; Zadig for the one-time WinUSB binding |
| Offline installer tests | Python 3.10+ (3.12 tested), standard library only; reading the repository's dist and Flash asset hashes |
| Upstream input | A read-only NOVA checkout containing `developer/src/ui.c`, `menu.c`, `gfx.c`, `can.c`, `filmdb.c`, `looks.c`, `assets.c`, `lutc.c`, `lut3d.c`, `cube.c` and headers |

The inspected upstream commit for the public README/docs is `a9cc1b0e83dbb9e46ed2e8461c1ce703b6fa3fb1`. The port's UI
transformer checks the exact content of two source files during build (hashes below); other upstream layout changes may
also require port updates. The local accepted build used a directory snapshot without its own `.git`; pinning a full
upstream commit/archive is still recommended for reproducible third-party releases.

Installed Python packages on the candidate build machine: Python 3.12.3, Pillow 12.2.0, PyUSB 1.3.1,
libusb-package 1.0.30.1, Unicorn 2.1.4, Capstone 5.0.7. The application build itself does not require Unicorn, Capstone
or PyUSB.

## 3. Building the application

From the repository root, with a sibling upstream checkout at `../nova-main`:

```powershell
python -m pip install -r developer/simulator/requirements.txt
python -B developer/src/build_app.py ../nova-main
```

`build_app.py` regenerates `developer/simulator/zh_i18n_data.h`, transforms upstream UI sources into
`developer/simulator/out/ui_g100d_generated.c`, and invokes ARM GCC. Outputs:

| File | What |
|---|---|
| `developer/simulator/out/G100DLDR.BIN` | Camera RAM/SD application; copy to SD root. Accepted v0.908 SHA-256 is `a0ede7275190e272e64422c560682f0ea36a3c3b69934e3aa85dba82755af469`, 413,216 B. |
| `developer/simulator/out/g100dldr_v9.elf` | Symbols/sections for layout checks. |
| object files | Build intermediates in the ignored `out/` directory. |

The build verifies six fixed trampoline addresses, `g_state == __bss_start`, film-canister lease size and RAM bounds.
It replaces BIN only after checks succeed. `developer/simulator/out` and generated `zh_i18n_data.h` are ignored by git.

To refresh the checked-in dist from a verified build, copy the BIN to `dist/firmware-v0.908/G100DLDR.BIN`, keep
`NOVALUTS.BIN` and update `dist/SHA256SUMS.txt` plus `installer/flash_manifest.json` if hashes change. This candidate's
dist was rebuilt this way.

## 4. The PC simulator

The simulator compiles the real NOVA colour/render code plus G100D platform stand-ins with MinGW-w64. From the
repository root, with `gcc` on PATH or `--cc` pointing to it:

```powershell
python -m pip install -r developer/simulator/requirements.txt
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe
$env:NOVA_LUT_PACK = "$PWD\dist\firmware-v0.908\NOVALUTS.BIN"   # optional, to see pack films
python -B developer/simulator/sim_v9_app.py
```

Use the mouse or arrow keys to navigate, Enter to select, Esc to go back, **P** for PLAY, **L** to change language.
Without `NOVA_LUT_PACK` the simulator starts with built-in choices. The full regression requires the pack plus a local
`TEALORNG.CUB` fixture:

```powershell
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe --test `
  --lut-pack dist/firmware-v0.908/NOVALUTS.BIN --sample-lut C:\path\to\TEALORNG.CUB
```

`TEALORNG.CUB` is not required to install or start NOVA. `--smoke` without pack writes four 960×640 PNGs under
`developer/simulator/out`.

Font selection defaults include HarmonyOS Sans SC Medium/Bold and Microsoft YaHei on Windows. Override with
`NOVA_CJK_REGULAR`, `NOVA_CJK_BOLD`. Generated glyph bitmap data differs if another font is used; the accepted candidate
was built with HarmonyOS Sans SC installed.

Pinned upstream UI inputs:

| Upstream file | SHA-256 |
|---|---|
| `developer/src/menu.c` | `97ff7bebd300ca83ed17d4aaaf092e241540149610e4d6e4aa8fe327c4184dc7` |
| `developer/src/ui.c` | `b487d98e686249768349c2185d18ebf616aca87a22ad98289477721325eb618e` |

## 5. Architecture

### 5.1 Startup paths on G100D V1.5

```text
Temporary RAM (public host flow; offline tested, hardware acceptance tracked in TESTPLAN.md)
  installer writes 92 B Stage-1 into all-FF program-RAM cave + 4 B call patch
  power-switch restart, battery stays installed
  stock boot -> SD volume registration at 0x04C4CB16 -> Stage-1
       -> original 0x04C4BEF4 registers volume
       -> clean/invalidate dcache, read A:\G100DLDR.BIN up to 448 KiB at 0x05380000
       -> rc < 8 or first word != 'G100' -> return stock
       -> dcache invalidate, invalidate icache, call 0x05380005 (g100d_main)
  g100d_main -> all-core I-cache maintenance, task_alive check via ThreadX TCB,
               clear .bss/.far, acre_tsk(nova_task, priority 150, 12 KiB stack)
  nova_task -> wait LCD -> NOVA.RUN breaker -> NOVA init -> install six verified runtime RAM hooks
               -> boot prompt, menu/input loop, watchdog/persist tick

Persistent Flash (advanced; camera updater performs R3)
  R2 flash-key stages project public key at 0x05232C32
  official updater writes signed key package 1.51 -> Flash trusts project key
  official updater writes signed loader package 1.52 -> Flash holds same 92 B Stage-1 + hook
  subsequent boots use the same Stage-1 path above; absent/invalid app returns stock
```

Only stock BOOT + loader changes are persistent in Flash mode. Feature hooks installed by the application at runtime
remain in RAM, so removing the battery removes active feature state even though the loader remains.

### 5.2 Modules

| Module | Role |
|---|---|
| `developer/src/entry.S` | `G100` magic, Thumb application entry, six trampolines and original call targets. |
| `developer/src/plat_g100d.c` | G100D platform: RTOS task, framebuffer/OSD, keys/touch, SD wrappers, runtime hooks, watchdog, JPEG request bridge and boot marker. |
| `developer/simulator/feat_g100d.c` | Ported NOVA features/state, config, card resources, LUTs, film metadata, persistence hooks. |
| `developer/simulator/pages_g100d.c`, `menu_g100d_port.c` | G100D page/menu definitions and adapters to upstream menu core. |
| Upstream `developer/src/gfx.c`; generated `ui_g100d_generated.c` | Upstream rendering/menu UI transformed for G100D layouts during build. |
| Upstream `developer/src/can.c`, `filmdb.c`, `looks.c`, `assets.c`, `lutc.c`, `lut3d.c`, `cube.c` | Upstream film-canister carousel, metadata, rendering and colour maths compiled against G100D SDK/platform shims; upstream is a separate build input. |
| `i18n_g100d.c`, `gen_zh_font.py`, `zh_i18n_data.h` | Bilingual lookup and compact CJK glyph generation. Generated header is ignored output. |
| `hud_g100d.h`, `scale43.h`, `video_g100d.h`, `lut_bake.h` | HUD/overlay drawing, 720×480→960×640 scaling, video/limit tables, packed LUT baking. |
| `sim_v9_dll.c`, `sim_v9_app.py`, `grain_host.c`, `still_grain.c` | PC stand-ins, simulator window/smoke and host-side grain model. |

### 5.3 RAM layout

G100D V1.5 `program` is loaded in writable RAM at base `0x04A80000`. The accepted v0.908 binary uses a 704 KiB tail
region; it is real silicon-specific layout, not a generic heap.

| Region | Range | Size/use | Headroom in v0.908 |
|---|---|---:|---:|
| `.far` / FARPOOL | `0x05340000..0x0537F680` | 259,712 B of 262,144 B | 2,432 B (`0x980`) |
| Image `.text+.data` | `0x05380000..0x053E4E20` | 413,216 B | Stage-1 reads up to 448 KiB; 45,536 B below window end |
| `.bss` | `0x053E50C0..0x053EFE80` | 44,480 B, hard limit `0x053F0000` | **384 B (`0x180`)** |
| `g_state` | `0x053E50C0` | diagnostics at start of `.bss` | Must match `installer/ram_image.py`; not the old v10.x addresses |

The six trampolines are pinned at `0x05380008`, `0x0538001A`, `0x0538002C`, `0x05380048`, `0x0538005A` and
`0x0538007C`. Any code/data growth can move `.bss`; rebuild checks `g_state == __bss_start` and installer constants are
tested against the public ELF's `0x053E50C0`.

### 5.4 Runtime hooks and failure controls

- `nova_task` waits up to about five seconds for LCD buffers; without them it sleeps, installs no hooks and writes no
  marker. It then checks `NOVA.RUN`: previous `starting` causes `skipped` and idle; `failed`/`skipped` can retry.
- The app installs hooks only after originals match the pinned two halfwords. Critical LUT/key/visibility mismatch rolls
  back installed hooks and writes `failed`. Touch hooks are checked into a bitmask. A heartbeat watchdog stands down UI
  hooks and lets keys pass to stock if the task stops ticking.
- Runtime patches clean/invalidate D-cache, use all-core `ICIALLUIS`/`BPIALLIS` where needed. The Stage-1's stock
  `icache_inv_all` alone is single-core; v0.10.10+ moved all-core maintenance into `g100d_main` before task creation.
- v0.908 layout/gates are not identical to older v10.11 builds. Use the measured ELF and current source, not old research
  addresses. The app's internal version is `NOVA_VERSION` from `preview_version.h`.

### 5.5 Colour and video details

Upstream `lut3d.c`/`lutc.c`/`cube.c` provide packed 9×9×9 table maths; the G100D bridge maps NOVA output stages into the
stock YCbCr table machinery. Film, tone, WB and card LUT composition are covered by PC regression. Hardware output for
final JPEG/RAW, Open Gate variants and synchro-scan flicker is covered in [TESTPLAN.md](TESTPLAN.md). JPEG grain follows
the original development request path; it is not a host post-process in camera builds.

## 6. Tests

### 6.1 Offline, public repository

```powershell
# Installer state machines + actual bundled asset hashes: 16 tests
python -B installer/tests/test_installer.py

# Rebuild from pinned source
python -B developer/src/build_app.py ../nova-main

# PC simulator regression and smoke (needs upstream checkout and separate TEALORNG.CUB fixture for full regression)
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe --test `
  --lut-pack dist/firmware-v0.908/NOVALUTS.BIN --sample-lut C:\path\to\TEALORNG.CUB
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe
python -B developer/simulator/sim_v9_app.py --smoke
```

Candidate results are recorded in [TESTPLAN.md](TESTPLAN.md): the v0.908 application and implemented features are
hardware-confirmed by the maintainer, reproducible BIN hash and PC regression/smoke pass, installer 16/16 and Flash
static checks pass, and the separate development Unicorn model passes 12/12. These offline tests open no real USB
camera and write no Flash; the new installer commands' hardware status is tracked separately.

### 6.2 Hardware

The v0.908 application has been tested and accepted on the camera by the maintainer, including every implemented video
function. The remaining installer acceptance matrix and reporting fields are in [TESTPLAN.md](TESTPLAN.md). Any physical
RAM/Flash operation needs the owner's explicit approval for that action. Historic prototype results are not used to
silently upgrade the new host installer or packaged Flash sequence.

### 6.3 Development-only validation assets

The full Unicorn RAM boot model, decrypted official firmware, archive snapshots, old `e5_loader.py` and signing/package
builders are development artifacts held outside this public repository. They contain or depend on private material and
are not needed for ordinary build/simulator/installer tests. Their prior reported results are evidence only for their
tested sample, not a promise about this exact candidate.

## 7. Card data files

| File | Required | Notes |
|---|---|---|
| `G100DLDR.BIN` | Yes for NOVA | Core app at SD root; accepted 413,216 B SHA-256 in `dist/SHA256SUMS.txt`. |
| `NOVALUTS.BIN` | Optional | 721,120 B; header `NLUT`, record size 2212 B; 326 film records. Two built-in V-Log entries can exist without it. |
| `NOVA.CFG`, `NOVA.NEW` | Generated | Version-2 text config with FNV integrity; CFG primary, NEW backup. No arbitrary corruption immunity beyond validated format/checksum. |
| `NOVA.RUN` | Generated | `starting`/`ready`/`skipped`/`failed` breaker marker. Card preparation rejects stale marker on first install. |
| `LOOK00.GXL..LOOK12.GXL` | Optional | Upstream-compatible card looks, header `GXL1`; not required for base app. |
| `LUTS/*.CUB`, `LUTnn.GX3` | Optional | Card-side user LUT formats and limits; 65³ currently refused. |
| `G100DV15.bin` | Flash update only | One verified project container in card root at the right Flash stage; not application config. |

Only place installation/asset files on a camera-formatted card. Keep backups; extraction to a subfolder or leaving
multiple update containers causes ambiguous startup/update.

## 8. Releases and installer assets

Three Flash packages of 105,410,048 B each are tracked with Git LFS under `installer/flash_assets/`. `key` and `loader`
are project-signed containers with plaintext diffs 64 B and 192 B; `restore` is project-signed with zero component
diff. `installer/project_public_key.json` is public material only. Private signing material is never committed.

This candidate is not a release tag. The pre-push, Git LFS, GitHub Release and hardware gates are in
[`tools/release/RELEASING.md`](../tools/release/RELEASING.md). Before any push, review the working tree and never
replay the private development Git history.

## 9. Licences and bundled data

The project is based on upstream NOVA (MIT + Commons Clause, not for sale). Keep the unmodified [LICENSE](../LICENSE).
Detailed credits and scope are in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md): upstream NOVA and the research
projects that informed the port, film LUT/recipe sources (including the t3mujinpack licence copies under
`developer/licenses/`), Barlow/Noto/Material Symbols notices, the HarmonyOS Sans SC-generated G100D bitmap glyph
situation, modified Panasonic
update containers, trademarks and the absence of private keys. Redistributors should verify the exact data/font
licence obligations for binaries they publish. Source builds regenerate fonts locally. No standalone commercial CJK
font file is committed.

## 10. What is not in this repository

- Private ECDSA signing scalar, key backups, AES firmware content keys, decrypted official firmware images and dev
  build histories.
- The large upstream NOVA checkout, upstream generator inputs not needed for this port's build, Panasonic firmware
  download, or an independent low-level camera recovery tool.
- The hardware acceptance record for the new unified installer commands and packaged Flash sequence as this exact
  release package. The v0.908 application itself is hardware-tested; those installer/package gates remain explicit.
- Unrelated `.cube` regression fixture `TEALORNG.CUB` or private HxC/PSD research archives; use your own compatible
  fixture for the optional full PC test command.

---

<a id="zh-cn"></a>
# NOVA 开发者指南

欢迎，爱动手钻研的你。本页说明 G100D 移植版的组成方式、如何在 PC 上构建和模拟它、如何运行离线检查，以及安装器与相机验证材料所在的位置。

> NOVA 在 G100D 上让代码在相机内部运行。请遵守本移植版的规则：**每次打补丁前先核对原始字节，宁可拒绝也不要猜测，绝不从应用程序写入 Flash，并保留一条有文档记录、可恢复至原厂固件的路径。** v0.908 应用程序已由维护者完成实机测试。新的主机端 RAM/Flash 安装器已通过离线测试，目前正作为这一确切发布包接受实机验收。

---

## 目录

**安装器：** 两条安装路线、协议、二进制不变式以及签名资产的处理方式见 [INSTALLER.md](INSTALLER.md)。**硬件测试：** [TESTPLAN.md](TESTPLAN.md)。**发布：** [`tools/release/RELEASING.md`](../tools/release/RELEASING.md)。

1. [仓库地图](#1-repository-map)
2. [环境要求](#2-requirements)
3. [构建应用程序](#3-building-the-application)
4. [PC 模拟器](#4-the-pc-simulator)
5. [架构](#5-architecture)
6. [测试](#6-tests)
7. [存储卡数据文件](#7-card-data-files)
8. [发布与安装器资产](#8-releases-and-installer-assets)
9. [许可证与捆绑数据](#9-licences-and-bundled-data)
10. [本仓库不包含的内容](#10-what-is-not-in-this-repository)

---

## 1. 仓库地图

```text
docs/                       user guide, screenshots, logo
  installation-first-time.md  choose RAM or Flash and prepare a stock V1.5 camera
  ram-mode.md                 temporary RAM route reference
  flash-mode.md               persistent Flash route and recovery boundary
  features.md, using-nova.md, troubleshooting.md
developer/
  src/                      G100D entry assembly, linker script, platform layer, headers, build_app.py
  simulator/                Windows simulator, build_sim.py, font generator, generated UI bridge, tests
  docs/                     startup, imaging, battery and JPEG-grain research notes
  licenses/                 upstream Barlow OFL and t3mujinpack licence/source notices redistributed with data
  DEVELOPERS.md             this page
  INSTALLER.md              installer internals and safety invariants
  TESTPLAN.md               hardware-confirmed v0.908 scope, offline evidence and installer acceptance matrix
installer/                  Windows host CLI, USB transport, pinned RAM image, tests, signed Flash assets
  flash_assets/             key / loader / restore containers (Git LFS or Release attachments)
tools/release/              CHANGELOG.md and RELEASING.md maintainer checklist
dist/                       verified prebuilt G100DLDR.BIN and optional NOVALUTS.BIN
```

上游 NOVA 是一个独立项目。其 `developer/src` 目录树是本移植版的**构建输入**。公共仓库并未把整棵上游目录树纳入版本库；请在传给构建脚本的路径上保留一份单独的检出副本。

## 2. 环境要求

| 用途 | 所需条件 |
|---|---|
| 构建相机应用程序 | PATH 中有 ARM GNU Toolchain 10.2.1（`arm-none-eabi-gcc`、`objcopy`、`nm`、`size`）；带 Pillow 的 Python 3.10+；用于生成中文字形的字体源 |
| 构建/运行 Windows 模拟器 | 64 位 MinGW-w64 GCC（已验收的候选版本使用 8.1），带 Tkinter 和 Pillow 的 Python 3.10+ |
| 运行 RAM/Flash 主机端安装器 | Windows x64、Python 3.12 x64、`installer/requirements.txt`：PyUSB 1.3.1、libusb-package 1.0.30.1；使用 Zadig 完成一次性的 WinUSB 绑定 |
| 离线安装器测试 | Python 3.10+（已在 3.12 上测试），仅使用标准库；读取仓库中 dist 与 Flash 资产的哈希值 |
| 上游输入 | 一份只读的 NOVA 检出副本，包含 `developer/src/ui.c`、`menu.c`、`gfx.c`、`can.c`、`filmdb.c`、`looks.c`、`assets.c`、`lutc.c`、`lut3d.c`、`cube.c` 及头文件 |

为公共 README/文档所检查的上游提交为 `a9cc1b0e83dbb9e46ed2e8461c1ce703b6fa3fb1`。本移植版的 UI 转换器在构建期间会校验两个源文件的确切内容（哈希见下文）；上游的其他布局变动也可能需要移植版随之更新。本地已验收的构建使用的是一份不含自身 `.git` 的目录快照；为了可复现的第三方发布，仍建议固定完整的上游提交或归档。

候选构建机器上已安装的 Python 包：Python 3.12.3、Pillow 12.2.0、PyUSB 1.3.1、libusb-package 1.0.30.1、Unicorn 2.1.4、Capstone 5.0.7。应用程序构建本身并不需要 Unicorn、Capstone 或 PyUSB。

## 3. 构建应用程序

在仓库根目录下执行，并假定同级位置有一份位于 `../nova-main` 的上游检出副本：

```powershell
python -m pip install -r developer/simulator/requirements.txt
python -B developer/src/build_app.py ../nova-main
```

`build_app.py` 会重新生成 `developer/simulator/zh_i18n_data.h`，将上游 UI 源文件转换为 `developer/simulator/out/ui_g100d_generated.c`，并调用 ARM GCC。输出如下：

| 文件 | 说明 |
|---|---|
| `developer/simulator/out/G100DLDR.BIN` | 相机 RAM/SD 应用程序；复制到 SD 卡根目录。已验收的 v0.908 SHA-256 为 `a0ede7275190e272e64422c560682f0ea36a3c3b69934e3aa85dba82755af469`，大小 413,216 B。 |
| `developer/simulator/out/g100dldr_v9.elf` | 用于布局检查的符号和节。 |
| 目标文件 | 位于被忽略的 `out/` 目录中的构建中间产物。 |

构建过程会校验六个固定跳板地址、`g_state == __bss_start`、胶片暗盒租约大小以及 RAM 边界。只有检查成功后才会替换 BIN。`developer/simulator/out` 和生成的 `zh_i18n_data.h` 均被 git 忽略。

若要用经过验证的构建刷新已签入的 dist，请将 BIN 复制到 `dist/firmware-v0.908/G100DLDR.BIN`，保留 `NOVALUTS.BIN`，并在哈希发生变化时更新 `dist/SHA256SUMS.txt` 以及 `installer/flash_manifest.json`。本候选版本的 dist 就是这样重新构建的。

## 4. PC 模拟器

模拟器使用 MinGW-w64 编译真实的 NOVA 色彩/渲染代码，以及 G100D 平台替身层。在仓库根目录下执行，确保 `gcc` 在 PATH 中，或用 `--cc` 指向它：

```powershell
python -m pip install -r developer/simulator/requirements.txt
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe
$env:NOVA_LUT_PACK = "$PWD\dist\firmware-v0.908\NOVALUTS.BIN"   # optional, to see pack films
python -B developer/simulator/sim_v9_app.py
```

使用鼠标或方向键导航，Enter 选择，Esc 返回，**P** 用于播放（PLAY），**L** 切换语言。未设置 `NOVA_LUT_PACK` 时，模拟器使用内置选项启动。完整回归测试需要该包以及本地的一份 `TEALORNG.CUB` 夹具：

```powershell
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe --test `
  --lut-pack dist/firmware-v0.908/NOVALUTS.BIN --sample-lut C:\path\to\TEALORNG.CUB
```

安装或启动 NOVA 都不需要 `TEALORNG.CUB`。不带该包的 `--smoke` 会在 `developer/simulator/out` 下写出四张 960×640 的 PNG 图像。

字体选择的默认项包括 HarmonyOS Sans SC Medium/Bold，以及在 Windows 上使用 Microsoft YaHei。可通过 `NOVA_CJK_REGULAR`、`NOVA_CJK_BOLD` 覆盖。使用其他字体时，生成的字形位图数据会有所不同；已验收的候选版本是在已安装 HarmonyOS Sans SC 的环境中构建的。

固定的上游 UI 输入文件：

| 上游文件 | SHA-256 |
|---|---|
| `developer/src/menu.c` | `97ff7bebd300ca83ed17d4aaaf092e241540149610e4d6e4aa8fe327c4184dc7` |
| `developer/src/ui.c` | `b487d98e686249768349c2185d18ebf616aca87a22ad98289477721325eb618e` |

## 5. 架构

### 5.1 G100D V1.5 上的启动路径

```text
Temporary RAM (public host flow; offline tested, hardware acceptance tracked in TESTPLAN.md)
  installer writes 92 B Stage-1 into all-FF program-RAM cave + 4 B call patch
  power-switch restart, battery stays installed
  stock boot -> SD volume registration at 0x04C4CB16 -> Stage-1
       -> original 0x04C4BEF4 registers volume
       -> clean/invalidate dcache, read A:\G100DLDR.BIN up to 448 KiB at 0x05380000
       -> rc < 8 or first word != 'G100' -> return stock
       -> dcache invalidate, invalidate icache, call 0x05380005 (g100d_main)
  g100d_main -> all-core I-cache maintenance, task_alive check via ThreadX TCB,
               clear .bss/.far, acre_tsk(nova_task, priority 150, 12 KiB stack)
  nova_task -> wait LCD -> NOVA.RUN breaker -> NOVA init -> install six verified runtime RAM hooks
               -> boot prompt, menu/input loop, watchdog/persist tick

Persistent Flash (advanced; camera updater performs R3)
  R2 flash-key stages project public key at 0x05232C32
  official updater writes signed key package 1.51 -> Flash trusts project key
  official updater writes signed loader package 1.52 -> Flash holds same 92 B Stage-1 + hook
  subsequent boots use the same Stage-1 path above; absent/invalid app returns stock
```

在 Flash 模式下，只有对原厂 BOOT 与 loader 的更改会持久保留。应用程序在运行时安装的功能钩子仍留在 RAM 中，因此即使 loader 仍然存在，拔出电池也会移除活动的功能状态。

### 5.2 模块

| 模块 | 作用 |
|---|---|
| `developer/src/entry.S` | `G100` 魔数、Thumb 应用程序入口、六个跳板以及原始调用目标。 |
| `developer/src/plat_g100d.c` | G100D 平台：RTOS 任务、帧缓冲/OSD、按键/触摸、SD 封装接口、运行时钩子、看门狗、JPEG 请求桥接以及启动标记。 |
| `developer/simulator/feat_g100d.c` | 移植的 NOVA 功能/状态、配置、存储卡资源、LUT、胶片元数据、持久化钩子。 |
| `developer/simulator/pages_g100d.c`、`menu_g100d_port.c` | G100D 页面/菜单定义，以及接向上游菜单核心的适配器。 |
| 上游 `developer/src/gfx.c`；生成的 `ui_g100d_generated.c` | 在构建期间为适配 G100D 布局而转换的上游渲染/菜单 UI。 |
| 上游 `developer/src/can.c`、`filmdb.c`、`looks.c`、`assets.c`、`lutc.c`、`lut3d.c`、`cube.c` | 上游的胶片暗盒轮播、元数据、渲染与色彩运算代码，针对 G100D SDK/平台垫片编译；上游是单独的构建输入。 |
| `i18n_g100d.c`、`gen_zh_font.py`、`zh_i18n_data.h` | 双语查找表与紧凑 CJK 字形生成。生成的头文件是被忽略的输出。 |
| `hud_g100d.h`、`scale43.h`、`video_g100d.h`、`lut_bake.h` | HUD/叠加层绘制、720×480→960×640 缩放、视频/限制表、打包 LUT 的烘焙。 |
| `sim_v9_dll.c`、`sim_v9_app.py`、`grain_host.c`、`still_grain.c` | PC 替身层、模拟器窗口/冒烟测试与主机端颗粒模型。 |

### 5.3 RAM 布局

G100D V1.5 的 `program` 加载到基址为 `0x04A80000` 的可写 RAM 中。已验收的 v0.908 二进制使用 704 KiB 的尾部区域；这是特定于真实芯片的布局，并非通用堆。

| 区域 | 范围 | 大小/用途 | v0.908 中的余量 |
|---|---|---:|---:|
| `.far` / FARPOOL | `0x05340000..0x0537F680` | 262,144 B 中的 259,712 B | 2,432 B（`0x980`） |
| 映像 `.text+.data` | `0x05380000..0x053E4E20` | 413,216 B | Stage-1 最多读取 448 KiB；距窗口末端还有 45,536 B 余量 |
| `.bss` | `0x053E50C0..0x053EFE80` | 44,480 B，硬上限 `0x053F0000` | **384 B（`0x180`）** |
| `g_state` | `0x053E50C0` | 位于 `.bss` 起始处的诊断数据 | 必须与 `installer/ram_image.py` 匹配；不是旧 v10.x 的地址 |

六个跳板固定在 `0x05380008`、`0x0538001A`、`0x0538002C`、`0x05380048`、`0x0538005A` 和 `0x0538007C`。任何代码或数据的增长都可能移动 `.bss`；重新构建时会检查 `g_state == __bss_start`，安装器常量也会针对公共 ELF 的 `0x053E50C0` 进行测试。

### 5.4 运行时钩子与故障控制

- `nova_task` 最多等待约五秒以获取 LCD 缓冲区；若等不到，它会休眠、不安装任何钩子，也不写入任何标记。随后它检查 `NOVA.RUN`：若先前的标记为 `starting`，则会导致 `skipped` 并进入空闲；`failed`/`skipped` 可以重试。
- 只有当原始内容与固定的两个半字都匹配时，应用才会安装钩子。关键的 LUT/密钥/可见性不匹配会回滚已安装的钩子，并写入 `failed`。触摸钩子记录在一个位掩码中。心跳看门狗会在任务停止跳动时停用 UI 钩子，并让按键传递给原厂固件。
- 运行时补丁会清理/失效 D-cache，并在需要时执行全核 `ICIALLUIS`/`BPIALLIS`。Stage-1 中原厂自带的 `icache_inv_all` 本身仅作用于单核；从 v0.10.10+ 开始，全核维护被移到创建任务之前的 `g100d_main` 中。
- v0.908 的布局和门控条件与更早的 v10.11 构建并不完全相同。请使用实测的 ELF 和当前源码，不要使用旧的研究地址。应用的内部版本是来自 `preview_version.h` 的 `NOVA_VERSION`。

### 5.5 色彩与视频细节

上游 `lut3d.c`/`lutc.c`/`cube.c` 提供打包的 9×9×9 表运算；G100D 桥接层将 NOVA 的输出阶段映射到原厂的 YCbCr 表机制中。胶片、色调、WB 与存储卡 LUT 的组合由 PC 回归测试覆盖。最终 JPEG/RAW、Open Gate 变体以及同步扫描频闪的硬件输出见 [TESTPLAN.md](TESTPLAN.md)。JPEG 颗粒沿用原始开发需求所指定的路径；在相机版本中，它不是主机端的后处理。

## 6. 测试

### 6.1 公共仓库中的离线测试

```powershell
# Installer state machines + actual bundled asset hashes: 16 tests
python -B installer/tests/test_installer.py

# Rebuild from pinned source
python -B developer/src/build_app.py ../nova-main

# PC simulator regression and smoke (needs upstream checkout and separate TEALORNG.CUB fixture for full regression)
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe --test `
  --lut-pack dist/firmware-v0.908/NOVALUTS.BIN --sample-lut C:\path\to\TEALORNG.CUB
python -B developer/simulator/build_sim.py --upstream ../nova-main --cc C:\mingw64\bin\gcc.exe
python -B developer/simulator/sim_v9_app.py --smoke
```

候选版本的测试结果记录在 [TESTPLAN.md](TESTPLAN.md) 中：v0.908 应用程序及已实现功能已由维护者完成实机确认，可复现的 BIN 哈希以及 PC 回归/冒烟测试均通过，安装器测试 16/16 与 Flash 静态检查均通过，独立的开发用 Unicorn 模型也以 12/12 通过。这些离线测试不会打开任何真实 USB 相机，也不会写入 Flash；新安装器命令的硬件状态另行跟踪。

### 6.2 硬件

v0.908 应用程序已由维护者在相机上测试并验收，涵盖所有已实现的视频功能。其余的安装器验收矩阵与报告字段见 [TESTPLAN.md](TESTPLAN.md)。任何针对实体设备的 RAM/Flash 操作都需要所有者对该操作给予明确批准。历史原型结果不会被用来悄然提升新主机端安装器或打包后的 Flash 更新序列的验收状态。

### 6.3 仅用于开发的验证资产

完整的 Unicorn RAM 启动模型、已解密的官方固件、归档快照、旧的 `e5_loader.py` 以及签名/打包构建工具，都是存放于本公共仓库之外的开发制品。它们包含或依赖私有材料，普通的构建、模拟器及安装器测试并不需要它们。它们先前报告的结果仅构成针对其所测试样本的证据，并不构成对这一确切候选版本的承诺。

## 7. 存储卡数据文件

| 文件 | 是否必需 | 说明 |
|---|---|---|
| `G100DLDR.BIN` | 运行 NOVA 时必需 | SD 卡根目录下的核心应用；已验收版本（413,216 B）的 SHA-256 见 `dist/SHA256SUMS.txt`。 |
| `NOVALUTS.BIN` | 可选 | 721,120 B；文件头为 `NLUT`，记录大小为 2212 B；共 326 条胶片记录。没有它时，仍可以有两条内置 V-Log 条目。 |
| `NOVA.CFG`、`NOVA.NEW` | 生成 | 带 FNV 完整性校验的版本 2 文本配置；CFG 为主配置，NEW 为备份。除了经过验证的格式与校验和，对任意损坏没有防护能力。 |
| `NOVA.RUN` | 生成 | `starting`/`ready`/`skipped`/`failed` 断路器标记。首次安装时，存储卡准备流程会拒绝陈旧标记。 |
| `LOOK00.GXL..LOOK12.GXL` | 可选 | 兼容上游的存储卡外观（looks），文件头为 `GXL1`；基础应用并不需要它们。 |
| `LUTS/*.CUB`、`LUTnn.GX3` | 可选 | 存储卡侧的用户 LUT 格式与限制；目前会拒绝 65³。 |
| `G100DV15.bin` | 仅用于 Flash 更新 | 在正确的 Flash 阶段，存储卡根目录下的一个经过验证的项目容器；不是应用程序配置。 |

请只在经过相机格式化的存储卡上放置安装文件或资产文件。请保留备份；解压到子文件夹或留下多个更新容器，都会导致启动或更新存在歧义。

## 8. 发布与安装器资产

三个大小各为 105,410,048 B 的 Flash 包由 Git LFS 跟踪，位于 `installer/flash_assets/` 下。`key` 与 `loader` 是由项目签名的容器，明文差异分别为 64 B 和 192 B；`restore` 同样由项目签名，但其组件差异为零。`installer/project_public_key.json` 仅包含公开材料。私有签名材料从不提交入库。

本候选版本不是发布标签。推送前检查、Git LFS、GitHub Release 和硬件验收门禁见 [`tools/release/RELEASING.md`](../tools/release/RELEASING.md)。在任何推送之前，请审查工作树，且绝不重放私有的开发 Git 历史。

## 9. 许可证与捆绑数据

本项目基于上游 NOVA（MIT + Commons Clause，不得出售）。请保留未经修改的 [LICENSE](../LICENSE)。详细致谢与范围见 [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)：上游 NOVA 以及为本移植提供参考的研究项目、胶片 LUT/配方来源（包括 `developer/licenses/` 下的 t3mujinpack 许可证副本）、Barlow/Noto/Material Symbols 的声明、由 HarmonyOS Sans SC 生成的 G100D 位图字形相关情况、经修改的 Panasonic 更新容器、商标，以及不包含任何私钥这一事实。再分发者应核实其发布的二进制文件在数据/字体许可证方面所承担的确切义务。从源码构建时会在本地重新生成字体。仓库中未提交任何独立的商业 CJK 字体文件。

## 10. 本仓库不包含的内容

- 私有 ECDSA 签名标量、密钥备份、AES 固件内容密钥、已解密的官方固件镜像以及开发构建历史。
- 庞大的上游 NOVA 检出副本、本移植构建不需要的上游生成器输入、Panasonic 固件下载，或独立的底层相机恢复工具。
- 针对新统一安装器命令以及作为这一确切发布包的打包 Flash 序列的硬件验收记录。v0.908 应用程序本身已通过实机测试；这些安装器/发布包门禁仍被明确保留，尚待实机验收。
- 无关的 `.cube` 回归夹具 `TEALORNG.CUB`，或私有的 HxC/PSD 研究归档；如需运行可选的完整 PC 测试命令，请使用你自己的兼容夹具。

