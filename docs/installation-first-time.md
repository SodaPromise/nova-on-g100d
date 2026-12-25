# Preparing your Lumix DC-G100D for NOVA (first-time installation)

**English** · [简体中文](#zh-cn)


[Home](../README.md) · **First-time installation** · [Using NOVA](using-nova.md) · [Features](features.md) · [Temporary RAM](ram-mode.md) · [Persistent Flash](flash-mode.md) · [Troubleshooting](troubleshooting.md)

> **Unofficial community modification. No warranty. Not affiliated with Panasonic.**
> This project uses a community-researched camera engineering interface and, on the persistent route, modified update
> containers signed by the project. It is not made, endorsed or supported by Panasonic. "Panasonic" and "Lumix" are
> trademarks of Panasonic Holdings Corporation. There is no warranty of any kind; using either route can affect your
> camera or its manufacturer warranty.

**Licence:** NOVA and the G100D port are free to use and share, not for sale (MIT with the Commons Clause). The full
upstream terms are in [`LICENSE`](../LICENSE); third-party components are listed in
[`THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md).

You are preparing **one Panasonic DC-G100D, internal model MC3231, running stock firmware V1.5**. There are two routes.
You choose one:

- **Temporary RAM (recommended first):** writes only volatile RAM, keeps working across power-switch restarts while the
  battery stays installed, and is cleared by removing the battery.
- **Persistent Flash (advanced):** uses the camera's own updater to write two project-signed packages. It leaves the
  project public key and a 92-byte SD loader in Flash. After that, NOVA starts from the card on every boot.

The container-header values **1.51, 1.52 and 1.53** distinguish the project packages; they are not Panasonic releases.
All three packages keep the original V1.5 program version stamps, so the camera's normal displayed firmware version is
expected to remain the stock version (reported as 1.5 / header content `0x0150`) after each update. Do not use the
displayed version to identify which project stage succeeded; follow the card-preparation and camera-update steps.

---

## In one paragraph

The repository contains the **NOVA application**, a Windows host installer (`installer/g100d_installer.py`), and the
Flash-route containers. You install Python and two pinned USB packages on Windows x64. First assign the camera's
**Fn4** button function to `AF/AE LOCK`; then put the camera in temporary service mode with **Fn4 + WB + DISP**, bind
`04DA:2370` to WinUSB, and run the command for your chosen route. RAM mode
writes a small loader and hook into RAM only. Flash mode first stages the project **public** key in RAM, then your
camera's own updater writes the first signed package; a second signed package installs the loader. Neither route needs a
private signing key on your computer.

## Which cameras

| Camera / firmware | Status |
|---|---|
| Panasonic LUMIX **DC-G100D**, model **MC3231**, stock firmware **V1.5** (`0x0150`) | Target of both installers. The **V0.913 Preview** application (Standard and S9 Menu Beta) and the **full Flash closed-loop workflow** (`flash-key` → 1.51 → 1.52 → 1.53 restore) have been hardware-tested and accepted end-to-end by the maintainer. Note: newer factory batches shipping with `0x0151` (V1.51) are deliberately refused by the version gate and are not supported yet. |
| Any other G100D firmware version | Not supported. Offsets, version anchors and signed packages differ. The installer checks two V1.5 version words and refuses a mismatch before writing. |
| DC-G100, GX80, GX85, GX9, S5 and other Lumix models | Not supported. Their files and installers are not interchangeable. |

Confirm the model and firmware in the camera menus before starting. The installer's read-only checks are a second gate,
not a substitute for checking that you picked up the right body.

## The risks, plainly

- **Temporary RAM route:** the expected worst case is a hung current power session or black screen. Remove all power
  (take out the battery) to discard temporary RAM and return to stock. A half-written RAM
  hook is also cleared this way. This route does not write Flash, but it still changes running camera code and can
  interrupt a photo/card write if misused.
- **Persistent Flash route:** the camera rewrites Flash twice during installation and once during restoration. If power
  is lost, contacts are unreliable, or an early-boot bug is hit, the camera may never start normally again. No
  independent recovery method is verified. Do not start without a full battery, reliable direct connections and the
  ability to leave the camera untouched during an update.
- **Restore is conditional.** The restore container works only while the camera still boots normally enough to enter
  the official updater and still trusts the project public key. It is not a service tool for a dead early boot path.
- **Application bugs are separate.** If NOVA on the card hangs while stock boot is healthy, power down, remove the NOVA
  card and start again. Card removal does not undo a Flash write or repair an early boot failure.

### Security: please read

- The project **public key** is distributed in `installer/project_public_key.json` and embedded in the signed packages.
  After installing Flash mode, the camera trusts updates signed with the matching project private key. That private key
  is held offline by the maintainer and is not in this repository. Treat those signed containers as security-sensitive
  software: use only copies whose SHA-256 matches `installer/flash_manifest.json`.
- `flash-key` only writes the public key into **volatile RAM**. The first signed package writes it persistently through
  the camera updater. Do not remove power between `flash-key` and confirming the first camera update.
- There are no automatic or over-the-air updates. Files change only when you copy them to SD or run an installer.
- Never publish `secrets/`, private signing material, decrypted official firmware or key backups. They are not required
  for either user route and are absent from this repository.

---

## What you need

- Panasonic LUMIX DC-G100D / MC3231 with stock firmware V1.5, battery charged to full, and a data-capable USB-C cable.
- A **camera-formatted SD card** (must contain a root `DCIM` directory; cards formatted only on a PC are refused as a
  safety guard). Back up photos and existing `NOVA.CFG` first. For a clean first install, move any old `NOVA.RUN` and
  old update packages off the card root.
- **Windows 10 or 11 x64**, Python **3.12 x64**, and the pinned packages:

  ```powershell
  python -m pip install -r installer/requirements.txt
  ```

  This installs PyUSB 1.3.1 and libusb-package 1.0.30.1. No private key, firmware decryption key, Capstone or pypdf is
  needed for either user route. The original G100D firmware decryption key is not distributed with this project;
  researchers who need it for interoperability work can request access from **sodaxunuo@gmail.com**.
- [Zadig](https://zadig.akeo.ie/) for the one-time WinUSB binding of the service interface. No kernel driver is
  bundled by this repository. Do not install a driver package from an unknown source.
- The repository with its ordinary small assets. Only the Flash route additionally needs the three signed containers in
  `installer/flash_assets/`: **download `flash-assets-v1.5.zip` from the GitHub Release attachments** and extract it
  into the repository root (recommended — avoids Git LFS bandwidth caps and 130-byte LFS pointers from *Download ZIP*).
  `ram-card` and `ram` work without those large files.

## Before connecting: temporary service mode and WinUSB

On a normal boot the camera exposes its mass-storage/PTP interfaces, not the engineering service interface. For this
project enter service mode manually each time it is needed. **On the G100D, first assign the Fn4 button function to
`AF/AE LOCK` in the camera's button settings**; the power-on combination relies on that assignment:

1. Power the camera **OFF** with the battery and SD card installed.
2. Hold **Fn4 (assigned to AF/AE LOCK) + WB + DISP** together.
3. Switch the power lever **ON** while holding all three, and release once the engineering screen appears.
4. Connect the data-capable USB cable directly to the Windows PC.

Run Zadig → **Options → List All Devices**, select the device with ID **04DA 2370**, target **WinUSB**, and install the
driver once. `04DA:2372` is the normal mass-storage mode and is not the installer interface. Depending on what Windows
already associated with the device, the engineering transport can be listed under a generic name; the vendor/product
ID is the identifying fact. Keep camera transfer software closed.

The installer waits **90 seconds** by default before each new USB session. Earlier research found the engineering
channel could accept only a variable, sometimes small number of commands per boot; the wait and small batches are
intentional. If a session stops early, use a power-switch OFF→ON back into service mode while keeping the battery
installed. Do not remove the battery during RAM installation.

---

## What happens: choose one route

| | **A · Temporary RAM** | **B · Persistent Flash** |
|---|---|---|
| Camera Flash written | No | Yes, by the camera updater |
| Power-switch restart | Loader can be reused in same battery session | Loader in Flash every boot |
| Battery removed | Temporary code cleared; NOVA gone until reactivated | Loader stays; NOVA starts when valid app is on the card |
| Host commands | `ram-card`, `ram` | `flash-card`, `flash-key` |
| Detailed reference | [Temporary RAM mode](ram-mode.md) | [Persistent Flash mode](flash-mode.md) |

**If this is your first install, pick A and stop there.** Only start B after A has worked on the body and you have read
[Persistent Flash mode](flash-mode.md).

### A · Temporary RAM

From the repository root in PowerShell, replace `E:\` with the SD card root:

```powershell
python -B installer/g100d_installer.py ram-card --sd E:\
```

The tool verifies `G100DLDR.BIN` and optional `NOVALUTS.BIN` against the manifest, copies them to the card root and
re-hashes the copies. It preserves `NOVA.CFG` and refuses a stale `NOVA.RUN`. Safely eject the card, insert it into the
camera, enter service mode as above and connect USB. Then:

```powershell
python -B installer/g100d_installer.py ram
```

Read the prompt, press Enter, and leave the camera connected during the 90-second settle period. The state machine:

1. Reads the two V1.5 version halfwords (`0x04B181E2`, `0x04B60000`), the mount-call block and cave block.
2. Requires the stock call `ff f7 ed f9`, and each planned cave halfword either untouched `ffff` or its exact target.
3. Writes at most **20 halfwords**, then reads the cave back. A full batch uses about 25 service commands.
4. If work remains, asks you to power-switch OFF→ON into service mode without removing the battery. Next session
   continues from retained RAM progress.
5. Expected progress: **20/62 → 40/62 → 60/62** after the first three sessions. The fourth writes the last two, then in
   the same session writes the two halfwords of the four-byte hook and reads them back.

The hook is at `0x04C4CB16`; the 92-byte loader and its support data are at `0x05275914..0x0527599F` in a verified
all-`FF` cave. Only the write plan in [`installer/ram_image.py`](../installer/ram_image.py) is allowed. No Flash or
EEPROM is written.

After the tool reports completion: unplug USB, power-switch OFF→ON **with battery installed**, wait for the NOVA boot
prompt and long-hold the configured entry key (default `DISP.`, about 550 ms). Open the menu, exit back to stock live
view, take a JPEG and try playback. `python -B installer/g100d_installer.py ram --status` is read-only. Before a
reboot, `ram --restore-hook` restores the four hook bytes to stock and verifies them. The simplest return to stock is
removing the battery.

### B · Persistent Flash

> [!WARNING]
> Follow [Persistent Flash mode](flash-mode.md) in full. The short sequence here is not a substitute for its failure
> boundaries. Only a full battery and uninterrupted power should be used. Each camera confirmation below performs R3.

Assuming the card is in a reader at `E:\`, and the current camera is stock V1.5:

```powershell
# 1. Prepare the key-stage card: signed key package + app assets
python -B installer/g100d_installer.py flash-card --step key --sd E:\
```

Insert the card into the camera. With Fn4 assigned to **AF/AE LOCK**, hold **Fn4 + WB + DISP** while switching ON,
connect USB, wait for the installer's settle period and run:

```powershell
python -B installer/g100d_installer.py flash-key
```

This R2 command stages the 32 halfwords of the project public key in **two resumable sessions (16 + 16 halfwords)**,
matching the RAM route's safe command budget. Every halfword in `0x05232C32..0x05232C71` must be either the known
Panasonic V1.5 public key or the project public key; any unknown byte causes an immediate stop. After the first 16
halfwords, switch power **OFF→ON back into service mode without removing the battery** to finish the remaining 16.

After success, unplug USB **without removing power**. Press the camera's **PLAYBACK** button, review the firmware-update
prompt, and confirm on the camera. The camera updater now performs the first R3 write: signed container header version
1.51, whose program payload differs from official V1.5 only by the 64-byte public key. Let the camera restart by itself.
Verify the camera still takes photos/plays back. Its displayed firmware version is expected to remain the original
1.5, because this package changes only the verifier key and the container header, not the program version stamps.

Remove the card after powering off, reconnect it to the PC and prepare stage 2:

```powershell
python -B installer/g100d_installer.py flash-card --step loader --sd E:\
```

This copies signed container 1.52 plus the verified core app and optional pack. Insert the card, power on normally and
press **PLAYBACK**. Confirm the update on the camera and leave it uninterrupted. This second R3 write adds the 92-byte
Stage-1 loader, path/state and hook: program payload differs from stock by 192 bytes. After the automatic restart the
loader should find `G100DLDR.BIN` and show NOVA's startup prompt. Hold the entry key to open it.

To restore official component contents later, first move the root `G100DLDR.BIN` to a backup folder. With the card at
`E:\`:

```powershell
python -B installer/g100d_installer.py flash-card --step restore --sd E:\
```

The tool refuses while `G100DLDR.BIN` or a legacy `MC3231e.upd` is present. Insert the recovery card, power on, press
**PLAYBACK**, and confirm on camera. Container 1.53 has all 37 official V1.5 component payloads unchanged and is signed
by the project key; the camera writes official contents back, including the Panasonic public key and removal of the
project loader. The normal firmware display remains the original V1.5 level; 1.53 is the recovery container's header,
not a new reported firmware version. Afterward this project's signed packages cannot install again until the
first-step RAM key staging is repeated. See [Restoring the camera](flash-mode.md#restoring-the-camera).

## Removing NOVA or turning it off

- **Temporary RAM:** take out the battery. Card files remain. To reactivate, insert it and run `ram`
  again. To temporarily stop a still-installed RAM hook on the current session, use `ram --restore-hook`.
- **Persistent Flash, day-to-day off:** power down, remove the SD card or move `G100DLDR.BIN` off its root, then start.
  The installed loader calls the stock path when the file is missing or its prefix is not `G100`. You do not need to
  uninstall the loader merely to stop using NOVA.
- **Persistent Flash, official contents back:** use the `restore` procedure above. It writes Flash once. Keep power and
  card undisturbed until restart. It removes the project loader and public key; it is not an independent unbrick tool.

## What has been tested

| Area | Evidence for this candidate |
|---|---|
| ARM application build | Reproducible from public source with ARM GNU Toolchain 10.2.1; V0.913 Preview Standard 279,828 B (SHA-256 `a689e068c0a1e47ecc652f3f73fb3ff74b8e9e075cfb370d28bfb1e730b580a2`) and S9 Menu Beta 360,316 B (SHA-256 `2d590d936378f6a73a91f26a5a47e3a2979f640c902d93de1e65a4f490645544`); trampolines and RAM bounds pass |
| Windows PC regression | Passes LUT/resource pack, config and failure retry, grain, input/display, OpenGate guards and related checks in MinGW-w64 build |
| New unified installer | 17/17 offline tests against simulated USB RAM, resumable 2-session `flash-key`, LFS pointer guard and real asset hashes; no camera opened |
| Flash containers | Static CRC32, project ECDSA P-256 signature, plaintext SHA-256 and official-program diff checks pass |
| Unicorn ARM branch model | 12/12 branches on current application and 92-byte loader package; firmware APIs and file/display/RTOS behaviour modelled |
| Physical camera | **V0.913 Preview application (Standard & S9 Menu Beta) and full Persistent Flash closed-loop workflow (`flash-key` → 1.51 → 1.52 → 1.53 restore) accepted end-to-end on real DC-G100D V1.5 hardware by the maintainer** |

Both the V0.913 Preview application and the Flash installer closed-loop sequence have been verified on hardware by the
maintainer. See [developer/TESTPLAN.md](../developer/TESTPLAN.md) for the full offline and hardware test matrix.

## After installing

- Keep `G100DLDR.BIN`, optional `NOVALUTS.BIN`, `NOVA.CFG` and personal LUT files at the SD root / documented folders.
- V0.913 settings save on idle without recording/menu activity; `NOVA.NEW` is the verified fallback. Preserve both
  when updating if you need settings. After Stage 2 Flash finishes, delete `G100DV15.bin` from the SD card root.
- Use only the configured entry key and read [Using NOVA](using-nova.md).
- Report issues with the fields in [Troubleshooting](troubleshooting.md#still-stuck): firmware, route, exact
  step, SD contents and reproducible behaviour. Do not send private keys or a full card image containing personal data.

## For developers

- Build, simulator, architecture and memory layout: [developer/DEVELOPERS.md](../developer/DEVELOPERS.md)
- Installer engine, USB protocol, binary invariants and packages: [developer/INSTALLER.md](../developer/INSTALLER.md)
- Offline evidence and hardware acceptance matrix: [developer/TESTPLAN.md](../developer/TESTPLAN.md)
- Publishing steps: [tools/release/RELEASING.md](../tools/release/RELEASING.md)

---

<a id="zh-cn"></a>
# 为 NOVA 准备你的 Lumix DC-G100D（首次安装）

[首页](../README.md) · **首次安装** · [使用 NOVA](using-nova.md) · [功能](features.md) · [临时 RAM](ram-mode.md) · [持久 Flash](flash-mode.md) · [故障排查](troubleshooting.md)

> **非官方社区修改。不提供任何担保。与 Panasonic 无关联。**
> 本项目使用经社区研究的相机工程接口，并在持久化路线上使用由项目签名的修改版更新
> 容器。它并非由 Panasonic 制作、认可或支持。"Panasonic" 和 "Lumix" 是
> Panasonic Holdings Corporation 的商标。本软件不附带任何形式的担保；使用任一
> 路线均可能影响你的相机或其制造商保修。

**许可证：** NOVA 和 G100D 移植版可免费使用和分享，但不得出售（MIT with the Commons Clause）。完整的上游条款见 [`LICENSE`](../LICENSE)；第三方组件列于 [`THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md)。

你正在准备**一台 Panasonic DC-G100D，内部型号 MC3231，运行原厂固件 V1.5**。有两条路线，你需要从中选择一条：

- **临时 RAM（首次推荐）：**仅写入易失性 RAM，在电池保持安装的情况下可跨电源开关重启继续工作，取出电池即会清除。
- **持久 Flash（高级）：**利用相机自带的更新程序写入两个由项目签名的包。它会在 Flash 中留下项目公钥和一个 92 字节的 SD 加载器。此后，每次启动时，NOVA 都从存储卡加载。

容器头值 **1.51、1.52 和 1.53** 用于区分项目包；它们并非 Panasonic 发布的版本。三个包都保留原始 V1.5 程序版本标记，因此每次更新后，相机正常显示的固件版本预计仍为原厂版本（报告为 1.5 / 头内容 `0x0150`）。不要用显示的版本来判断哪个项目阶段已成功；请按照存储卡准备和相机更新步骤操作。

---

## 一段话概述

仓库包含 **NOVA 应用程序**、一个 Windows 主机安装器（`installer/g100d_installer.py`）以及 Flash 路线容器。你要在 Windows x64 上安装 Python 和两个锁定版本的 USB 包。首先将相机的 **Fn4** 按钮功能指定为 `AF/AE LOCK`；然后通过 **Fn4 + WB + DISP** 让相机进入临时服务模式，将 `04DA:2370` 绑定到 WinUSB，并运行所选路线对应的命令。RAM 模式仅将一个小型加载器和钩子写入 RAM。Flash 模式先在 RAM 中暂存项目**公钥**，然后由相机自带的更新程序写入第一个签名包；第二个签名包安装加载器。两条路线都不需要在你的计算机上保存私有签名密钥。

## 适用相机

| 相机 / 固件 | 状态 |
|---|---|
| Panasonic LUMIX **DC-G100D**、型号 **MC3231**、原厂固件 **V1.5**（`0x0150`） | 两个安装器均以此为目标配置。**V0.913 Preview** 应用（标准版与 S9 菜单 Beta 版）以及**持久化 Flash 全流程闭环**（`flash-key` → 1.51 → 1.52 → 1.53 恢复）均已由维护者在实机上完成端到端验收。注意：新批次出厂预装 `0x0151`（V1.51）的机身会被版本锚点安全拦截，目前暂不支持。 |
| 任何其他 G100D 固件版本 | 不受支持。偏移量、版本锚点和签名包均不同。安装器会检查两个 V1.5 版本字，并在写入前拒绝不匹配的情况。 |
| DC-G100、GX80、GX85、GX9、S5 及其他 Lumix 型号 | 不受支持。它们的文件和安装器不可互换。 |

开始前，请在相机菜单中确认型号和固件。安装器的只读检查是第二道关口，不能代替确认你拿到的是正确的机身。

## 明确说明风险

- **临时 RAM 路线：**预期的最坏情况是当前通电会话卡死或黑屏。断开所有电源（取出电池）以丢弃临时 RAM 并返回原厂状态。写了一半的 RAM 钩子也会由此清除。此路线不写入 Flash，但仍会改动正在运行的相机代码，若使用不当，可能中断照片/存储卡写入。
- **持久 Flash 路线：**安装期间相机会重写 Flash 两次，恢复期间重写一次。如果断电、触点不可靠或触发早期启动缺陷，相机可能再也无法正常启动。尚无经验证的独立恢复方法。电池未充满、没有可靠的直连连接，或无法在更新期间保持相机不受打扰时，请不要开始。
- **恢复是有条件的。**只有当相机仍能正常启动到足以进入官方更新程序、且仍信任项目公钥时，恢复容器才有效。它不是用于早期启动路径已失效设备的维修工具。
- **应用程序缺陷是另一回事。**若卡上的 NOVA 卡死，而原厂启动正常，请关机、取出 NOVA 卡后重新启动。取出卡不能撤销 Flash 写入，也不能修复早期启动故障。

### 安全：请阅读

- 项目**公钥**分发在 `installer/project_public_key.json` 中，并内嵌于签名包中。安装 Flash 模式后，相机信任使用匹配项目私钥签名的更新。该私钥由维护者离线保管，不在此仓库中。请将这些签名容器视为安全敏感的软件：只使用 SHA-256 与 `installer/flash_manifest.json` 匹配的副本。
- `flash-key` 仅将公钥写入**易失性 RAM**。第一个签名包通过相机更新程序将其持久写入。在 `flash-key` 之后到确认第一次相机更新完成之前，不要断开电源。
- 没有自动更新或空中下载（OTA）更新。只有当你将文件复制到 SD 卡或运行安装器时，文件才会改变。
- 切勿公开 `secrets/`、私有签名材料、解密后的官方固件或密钥备份。两条用户路线均不需要这些内容，本仓库中也不包含它们。

---

## 你需要准备什么

- Panasonic LUMIX DC-G100D / MC3231，运行原厂固件 V1.5，电池充满，以及一根支持数据传输的 USB-C 线缆。
- 一张**经相机格式化**的 SD 卡（根目录必须有 `DCIM` 文件夹；仅在电脑上格式化的空卡会被脚本安全拦截）。先备份照片和现有 `NOVA.CFG`。为进行干净的首次安装，请将任何旧的 `NOVA.RUN` 和旧更新包移出存储卡根目录。
- **Windows 10 或 11 x64**、Python **3.12 x64**，以及以下锁定版本的包：

  ```powershell
  python -m pip install -r installer/requirements.txt
  ```

  这会安装 PyUSB 1.3.1 和 libusb-package 1.0.30.1。两条用户路线均不需要私钥、固件解密密钥、Capstone 或 pypdf。本项目不随仓库分发 G100D 原厂固件解密密钥；确因互操作性研究需要该密钥的研究者，可发邮件至 **sodaxunuo@gmail.com** 申请。
- [Zadig](https://zadig.akeo.ie/) 用于对服务接口进行一次性 WinUSB 绑定。本仓库不捆绑任何内核驱动程序。不要从未知来源安装驱动程序包。
- 常规小型资源随仓库附带。只有 Flash 路线额外需要 `installer/flash_assets/` 中的三个签名容器：**推荐直接从 GitHub Release 附件下载 `flash-assets-v1.5.zip`** 并解压到仓库根目录（不占 Git LFS 流量，也避免点 Download ZIP 拿到 130 字节占位文件）。`ram-card` 和 `ram` 不需要这些大文件。

## 连接之前：临时服务模式与 WinUSB

正常启动时，相机暴露的是大容量存储/PTP 接口，而不是工程服务接口。使用本项目时，每次需要都要手动进入服务模式。**在 G100D 上，请先在相机的按钮设置中将 Fn4 按钮功能指定为 `AF/AE LOCK`**；开机组合键依赖这一指定：

1. 在电池和 SD 卡均已安装的情况下将相机关机（**OFF**）。
2. 同时按住 **Fn4（已指定为 AF/AE LOCK）+ WB + DISP**。
3. 在按住三者的同时将电源拨杆拨至 **ON**，工程界面出现后松开。
4. 使用支持数据传输的 USB 线缆直接连接到 Windows PC。

运行 Zadig → **Options → List All Devices**，选择 ID 为 **04DA 2370** 的设备，目标为 **WinUSB**，并安装一次驱动程序。`04DA:2372` 是正常的大容量存储模式，不是安装器接口。取决于 Windows 已为该设备关联的驱动，工程传输接口可能以通用名称列出；厂商/产品 ID 才是识别依据。请保持相机传输软件处于关闭状态。

安装器在每次新的 USB 会话之前默认等待 **90 秒**。早期研究发现，工程通道每次启动只能接受数量不定、有时很少的命令；这段等待和小批次处理是有意为之。如果会话提前停止，请在保持电池安装的情况下通过电源开关 OFF→ON 重新进入服务模式。RAM 安装期间不要取出电池。

---

## 会发生什么：选择一条路线

| | **A · 临时 RAM** | **B · 持久 Flash** |
|---|---|---|
| 相机 Flash 被写入 | 否 | 是，由相机更新程序写入 |
| 电源开关重启 | 加载器可在同一电池会话中重复使用 | 每次启动时从 Flash 加载加载器 |
| 取出电池 | 临时代码被清除；在重新激活前 NOVA 消失 | 加载器保留；当卡上存在有效应用时，NOVA 启动 |
| 主机命令 | `ram-card`、`ram` | `flash-card`、`flash-key` |
| 详细参考 | [临时 RAM 模式](ram-mode.md) | [持久 Flash 模式](flash-mode.md) |

**如果这是你首次安装，请选择 A 并到此为止。**只有在 A 已在这台机身上成功运行，且你已阅读[持久 Flash 模式](flash-mode.md)之后，才开始 B。

### A · 临时 RAM

在仓库根目录的 PowerShell 中，将 `E:\` 替换为 SD 卡根目录：

```powershell
python -B installer/g100d_installer.py ram-card --sd E:\
```

工具会根据清单校验 `G100DLDR.BIN` 和可选的 `NOVALUTS.BIN`，将它们复制到存储卡根目录，并重新计算副本的哈希。它会保留 `NOVA.CFG`，并拒绝过期的 `NOVA.RUN`。安全弹出存储卡，将其插入相机，按上述方法进入服务模式并连接 USB。然后运行：

```powershell
python -B installer/g100d_installer.py ram
```

阅读提示，按 Enter，并在 90 秒稳定等待期间保持相机连接。状态机如下：

1. 读取两个 V1.5 版本半字（`0x04B181E2`、`0x04B60000`）、挂载调用块和 cave 块。
2. 要求原厂调用为 `ff f7 ed f9`，且每个计划写入的 cave 半字要么是未改动的 `ffff`，要么正好是目标值。
3. 最多写入 **20 个半字**，然后回读 cave。一个完整批次约使用 25 条服务命令。
4. 如果仍有工作，会要求你在不取出电池的情况下通过电源开关 OFF→ON 重新进入服务模式。下一会话从保留的 RAM 进度继续。
5. 预期进度：前三个会话后为 **20/62 → 40/62 → 60/62**。第四个会话写入最后两个半字，然后在同一会话中写入四字节钩子的两个半字并回读。

钩子位于 `0x04C4CB16`；92 字节加载器及其支持数据位于经确认全为 `FF` 的 cave 中的 `0x05275914..0x0527599F`。只允许执行 [`installer/ram_image.py`](../installer/ram_image.py) 中的写入计划。不会写入 Flash 或 EEPROM。

工具报告完成后：拔下 USB，**在电池已安装的情况下**通过电源开关 OFF→ON，等待 NOVA 启动提示，然后长按已配置的进入按键（默认 `DISP.`，约 550 ms）。打开菜单，退出回到原厂实时取景，拍摄一张 JPEG 并尝试回放。`python -B installer/g100d_installer.py ram --status` 为只读。重启前，`ram --restore-hook` 会将四个钩子字节恢复为原厂值并进行校验。返回原厂状态最简单的方法是取出电池。

### B · 持久 Flash

> [!WARNING]
> 请完整遵循[持久 Flash 模式](flash-mode.md)。这里的简短流程不能替代其中的故障边界。只应使用充满电的电池和不间断的电源。下面的每次相机确认都会执行 R3。

假定存储卡位于读卡器中的 `E:\`，且当前相机运行原厂 V1.5：

```powershell
# 1. Prepare the key-stage card: signed key package + app assets
python -B installer/g100d_installer.py flash-card --step key --sd E:\
```

将存储卡插入相机。在 Fn4 已指定为 **AF/AE LOCK** 的情况下，开机时按住 **Fn4 + WB + DISP**，连接 USB，等待安装器的稳定等待期结束，然后运行：

```powershell
python -B installer/g100d_installer.py flash-key
```

这条 R2 命令将 32 个公钥半字**分两轮断点续传写入（16 + 16 半字，每轮 ≤20 条 USB 命令）**，与 RAM 路线保持同等安全预算。`0x05232C32..0x05232C71` 处每个半字都必须等于已知 Panasonic V1.5 公钥或目标项目公钥，遇到任何未知字节都会立即停止。第一轮写完 16 个半字后，**不要拔出电池**，按提示拨电源开关 OFF→ON 重进工程模式即可续写剩余 16 个半字并回读校验。

成功后，拔下 USB，**不要断开电源**。按相机的 **PLAYBACK** 按钮，查看固件更新提示，并在相机上确认。相机更新程序现在执行第一次 R3 写入：签名容器头版本为 1.51，其程序有效载荷与官方 V1.5 的差异仅在于 64 字节公钥。让相机自行重启。确认相机仍可拍摄照片/回放。其显示的固件版本预计仍为原始 1.5，因为此包只更改验证器密钥和容器头，不更改程序版本标记。

关机后取出存储卡，将其重新连接到 PC，并准备第 2 阶段：

```powershell
python -B installer/g100d_installer.py flash-card --step loader --sd E:\
```

这会复制签名容器 1.52，以及经验证的核心应用和可选包。插入存储卡，正常开机并按 **PLAYBACK**。在相机上确认更新，并确保更新不被打断。第二次 R3 写入会加入 92 字节的 Stage-1 加载器、路径/状态和钩子：程序有效载荷与原厂的差异为 192 字节。自动重启后，加载器应能找到 `G100DLDR.BIN` 并显示 NOVA 的启动提示。长按进入按键即可打开。

以后若要恢复官方组件内容，先将根目录的 `G100DLDR.BIN` 移到备份文件夹。在存储卡位于 `E:\` 的情况下运行：

```powershell
python -B installer/g100d_installer.py flash-card --step restore --sd E:\
```

只要存在 `G100DLDR.BIN` 或旧版 `MC3231e.upd`，工具就会拒绝执行。插入恢复卡，开机，按 **PLAYBACK**，并在相机上确认。容器 1.53 包含全部 37 个未改动的官方 V1.5 组件有效载荷，并由项目密钥签名；相机会写回官方内容，包括恢复 Panasonic 公钥，并移除项目加载器。正常固件显示仍为原始 V1.5 级别；1.53 是恢复容器的头版本，不是新报告的固件版本。此后，在重复第一步的 RAM 密钥暂存之前，本项目的签名包无法再次安装。见[恢复相机](flash-mode.md#restoring-the-camera)。

## 移除 NOVA 或将其关闭

- **临时 RAM：**取出电池。卡上文件保留。要重新激活，请重新装入电池并再次运行 `ram`。若要临时停止当前会话中仍安装的 RAM 钩子，请使用 `ram --restore-hook`。
- **持久 Flash，日常停用：**关机，取出 SD 卡或将 `G100DLDR.BIN` 移出根目录，然后启动。当文件缺失或前缀不是 `G100` 时，已安装的加载器会调用原厂路径。仅仅为了停止使用 NOVA，无需卸载加载器。
- **持久 Flash，恢复官方内容：**使用上面的 `restore` 流程。它会写入 Flash 一次。在重启前保持电源和存储卡不受干扰。它会移除项目加载器和公钥；它不是独立的变砖恢复工具。

## 已测试的内容

| 领域 | 针对此候选版本的证据 |
|---|---|
| ARM 应用程序构建 | 可使用 ARM GNU Toolchain 10.2.1 从公开源码重现；V0.913 Preview 标准版 279,828 B（SHA-256 `a689e068c0a1e47ecc652f3f73fb3ff74b8e9e075cfb370d28bfb1e730b580a2`）、S9 菜单 Beta 版 360,316 B（SHA-256 `2d590d936378f6a73a91f26a5a47e3a2979f640c902d93de1e65a4f490645544`）；trampolines 和 RAM 边界检查通过 |
| Windows PC 回归测试 | 在 MinGW-w64 构建中通过 LUT/资源包、配置与失败重试、颗粒、输入/显示、OpenGate 防护及相关检查 |
| 新的统一安装器 | 针对模拟 USB RAM、两轮断点续传 `flash-key`、LFS 占位检测和真实资源哈希的 17/17 项离线测试通过；未打开相机 |
| Flash 容器 | 静态 CRC32、项目 ECDSA P-256 签名、明文 SHA-256 和官方程序差异检查均通过 |
| Unicorn ARM 分支模型 | 在当前应用程序和 92 字节加载器包上覆盖 12/12 条分支；对固件 API 以及文件/显示/RTOS 行为进行了建模 |
| 实体相机 | **V0.913 Preview 应用（标准版与 S9 菜单 Beta 版）及持久化 Flash 全流程闭环（`flash-key` → 1.51 → 1.52 → 1.53 恢复）均已由维护者在 DC-G100D V1.5 实机上端到端验收通过** |

V0.913 Preview 应用本体与持久化 Flash 全流程闭环均已完成实机验收。完整测试矩阵见 [developer/TESTPLAN.md](../developer/TESTPLAN.md)。

## 安装之后

- 将 `G100DLDR.BIN`、可选的 `NOVALUTS.BIN`、`NOVA.CFG` 和个人 LUT 文件保留在 SD 根目录 / 文档指定的文件夹中。
- V0.913 的设置会在空闲且没有录制/菜单活动时保存；`NOVA.NEW` 是经验证的备用文件。更新时如需保留设置，请同时保留两者。阶段 2 Flash 刷完后建议删除卡根目录的 `G100DV15.bin`。
- 仅使用已配置的进入按键，并阅读[使用 NOVA](using-nova.md)。
- 报告问题时，请使用[故障排查](troubleshooting.md#still-stuck)中的字段：固件、路线、确切步骤、SD 内容以及可复现的行为。不要发送私钥或包含个人数据的完整存储卡镜像。

## 开发者参考

- 构建、模拟器、架构与内存布局：[developer/DEVELOPERS.md](../developer/DEVELOPERS.md)
- 安装器引擎、USB 协议、二进制不变量与包：[developer/INSTALLER.md](../developer/INSTALLER.md)
- 离线证据与硬件验收矩阵：[developer/TESTPLAN.md](../developer/TESTPLAN.md)
- 发布步骤：[tools/release/RELEASING.md](../tools/release/RELEASING.md)
