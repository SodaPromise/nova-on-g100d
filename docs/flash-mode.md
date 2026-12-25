# Persistent Flash mode

**English** · [简体中文](#zh-cn)


[Home](../README.md) · [First-time installation](installation-first-time.md) · [Temporary RAM](ram-mode.md) · **Persistent Flash** · [Troubleshooting](troubleshooting.md)

> [!WARNING]
> **Risk tier R3: camera Flash is rewritten.** An interrupted write, unreliable power/contact or an early-boot failure can
> leave the camera unable to start. The project has no verified independent recovery method. The restore container
> helps only while the camera still boots and enters its official updater. Use a full battery and reliable direct
> connections. Choose [Temporary RAM](ram-mode.md) first unless persistence is worth this risk.

Persistent mode installs a **small loader**, not the full application. NOVA itself stays on SD and loads into RAM. App
updates replace card files only; they do not rewrite Flash.

## What is installed

1. The camera verifier uses the project's ECDSA P-256 **public key**. The private key is held offline and never appears
   in this repository.
2. Signed container **1.51** (`key`) differs from official V1.5 `program` by exactly 64 bytes at `0x7B2C32`: the public
   key. It installs no loader yet.
3. Signed container **1.52** (`loader`) contains the project public key plus the current **92-byte Stage-1**, 16-byte
   path, 16-byte state and four-byte mount hook. Its decrypted `program` differs from official V1.5 by exactly 192
   bytes. This is the only persistent loader installation.
4. On each stock boot that mounts SD, Stage-1 calls the original volume registration, tries `A:\G100DLDR.BIN`, checks
   the first four bytes `G100`, invalidates caches, loads at most 448 KiB at `0x05380000` and enters the application. A
   missing, short or wrong-prefix file returns to the stock path.
5. Signed container **1.53** (`restore`) has all 37 official V1.5 component payloads byte-identical to stock. Only the
   container version/header/signature differ. The official updater can write it while the persistent project public key
   is still trusted, restoring official component contents, the Panasonic public key and removing the project loader.

| Package ID | Card preparation | Container version | `program` diff vs official V1.5 | Purpose |
|---|---|---:|---:|---|
| `key` | `flash-card --step key --sd E:\` | 1.51 | 64 B | First update; makes persistent Flash trust project signatures |
| `loader` | `flash-card --step loader --sd E:\` | 1.52 | 192 B | Installs 92-byte Stage-1 and leaves the application on SD |
| `restore` | `flash-card --step restore --sd E:\` | 1.53 | 0 B | Writes official component contents back |

All three are MC3231 UPD containers of 105,410,048 bytes. Hashes and sizes are fixed in
[`installer/flash_manifest.json`](../installer/flash_manifest.json). Older 96-byte loader `.upd` files and historical
probe packages are not part of this route.

## Requirements and signed assets

- Complete the Windows/Python/Zadig preparation in [First-time installation](installation-first-time.md). Only Windows
  x64 is targeted by this candidate's installer scripts.
- **Recommended:** download **`flash-assets-v1.5.zip`** from the **GitHub Release attachments** and extract it into
  the repository root so the three signed containers land at `installer/flash_assets/{key,loader,restore}/G100DV15.bin`
  (avoids Git LFS bandwidth limits and 130-byte LFS pointer files from *Download ZIP*).
- Make sure your SD card has been **formatted in the camera** (so the root contains a `DCIM` directory; cards formatted
  only on a PC are refused by `flash-card` as a safety guard).
- `python -B installer/g100d_installer.py flash-card` verifies the selected package, core app and optional pack against
  the manifest before and after copying. A file name alone is not trusted.
- [`installer/project_public_key.json`](../installer/project_public_key.json) holds only public coordinates and the
  64-byte little-endian public point. It cannot sign new firmware. No AES content key or private signing scalar is
  present.
- Battery fully charged; card reader and USB connections reliable; no camera-transfer application attached; root must
  contain only the update file intended for the current step. Start from stock V1.5. Do not repeat earlier stages on an
  already modified camera.

## Stage 1: enable the project public key in Flash

### Prepare the key card (file-only)

From the repository root, with the card at `E:\`:

```powershell
python -B installer/g100d_installer.py flash-card --step key --sd E:\
```

The card root receives `G100DV15.bin` from `installer/flash_assets/key/`, plus `G100DLDR.BIN` and optional
`NOVALUTS.BIN`. A stale `NOVA.RUN` or legacy `MC3231e.upd` causes refusal. Safely eject the card.

### Stage the public key in RAM (R2)

First assign the G100D **Fn4** button to `AF/AE LOCK` in the camera's button settings. Insert the card, enter temporary
service mode with **Fn4 (assigned to AF/AE LOCK) + WB + DISP**, connect USB, wait for the settle countdown and run:

```powershell
python -B installer/g100d_installer.py flash-key
```

This command is **R2 only** and writes the 32 halfwords in **two resumable sessions (16 + 16 halfwords, ≤20 USB
commands per session)** so it stays well inside the engineering channel's session budget. It checks both V1.5 version
halfwords and reads the 1 KiB block at `0x05232C00`. Every halfword in `0x05232C32..0x05232C71` must be either the
known Panasonic V1.5 public key or the project public key; any unknown byte or version-anchor mismatch is refused before
writing. After the first 16 halfwords, switch power **OFF→ON back into service mode without removing the battery** and
press Enter to write the remaining 16 halfwords and read back the whole block. It does not invoke an updater.

After success:

1. Unplug USB. **Do not power off, pull the battery or interrupt this session.** The staged RAM key is volatile.
2. Press **PLAYBACK**. The camera should display its firmware-update prompt for `G100DV15.bin`.
3. Confirm on the camera. The official updater now performs R3, writes the 64-byte key change and restarts itself.
4. Check the camera starts normally and still takes photos/plays back. Its displayed firmware version is expected to
   stay at the original V1.5 level: the 1.51 value is the container header, and the `program` change is only the 64-byte
   public key, not the program version stamps. Flash now trusts project signatures; this was the key-enabling stage,
   so the SD loader/app still start in the next stage.

If the camera rejects the package as invalid/signature/version: stop and record the message. A full power cycle reloads
the stock RAM key. Verify camera model, stock V1.5 starting point, root filename and package SHA-256. If `flash-key`
was interrupted mid-write, its partial RAM key is not stock; power-cycle to reload stock RAM before retrying.

## Stage 2: install the 92-byte SD loader in Flash

Power the camera off, remove the SD card and connect it to the PC. Reuse the same card root:

```powershell
python -B installer/g100d_installer.py flash-card --step loader --sd E:\
```

This replaces root `G100DV15.bin` with the verified 1.52 container and writes/keeps the verified core and optional pack.
Eject and insert the card into the camera.

1. Power on normally and reach a playback-accessible state; press **PLAYBACK**.
2. The camera should prompt for the next update. Confirm on the camera. Keep power, cable and card untouched.
3. The camera writes Flash and restarts. The persistent loader now finds `G100DLDR.BIN`; NOVA's boot prompt should
   appear. Hold the configured entry key (default `DISP.`) to open the menu.
4. Check normal photo/playback; the displayed firmware version is expected to remain the stock V1.5 level. If the stock
   camera works but NOVA does not appear, power down, remove the battery, remove the NOVA application or card and return
   to the stock path. Verify the card and hash.

After a successful stage 2, delete `G100DV15.bin` from the SD card root to avoid accidental update prompts later. Do
not run Flash installers again for routine updates — replace only `G100DLDR.BIN` and optional `NOVALUTS.BIN` on the
card and preserve `NOVA.CFG`.

## Restoring the camera

Use this to write official component contents back through the installed trusting updater. It needs a camera that
boots normally and can enter its official update prompt; it is **not** an independent unbrick procedure.

1. Power off and remove the SD card. On the PC, move `G100DLDR.BIN` from the card root to a backup directory. Also
   remove any old `MC3231e.upd`. `flash-card` deliberately refuses while either is present.
2. With the card at `E:\`, run:

   ```powershell
   python -B installer/g100d_installer.py flash-card --step restore --sd E:\
   ```

   Only the verified 1.53 restore container is copied as `G100DV15.bin`.
3. Insert the card, power on, press **PLAYBACK**, and confirm the recovery update. Do not interrupt power or card.
4. After the camera restarts, all 37 official component payloads are back and the project loader/public key are gone.
   The normal firmware display remains the original V1.5 level; 1.53 is the container header, not a new program
   version. SD photos and `NOVA.CFG` are not erased by the update.
5. Future project-signed Flash packages no longer verify under the restored Panasonic key. To reinstall later, begin
   again with the RAM `flash-key` stage.

## Failure boundaries

| State | What it means | Action |
|---|---|---|
| Card NOVA app hangs, loader and stock early boot are healthy | Application-level failure | Power down, remove the NOVA card, restart; loader should return to stock |
| `flash-key` fails to find device/key/version | No Flash write occurred | Check engineering mode, cable, driver, stock V1.5 anchor; power-cycle clears any partial RAM state |
| First camera update rejected while stock still starts | Flash contents still prior state | Do not repeat blindly. Check package header 1.51 is newer than stock 1.50, manifest hash, card root, full battery; power-cycle and retry carefully once, otherwise stop |
| Second update rejected while camera still starts normally after the first update | Loader probably not written yet | Remove card to use stock path; verify package is loader header 1.52, hashes, root contents, and no stale `NOVA.RUN`; stop on repeated failure |
| Update interrupted, loader/early stock boot hangs, camera cannot start | Persistent Flash tampering is not undone by removing the card; no verified independent recovery method | Stop repeated blind retries. The restore package cannot be used unless the camera reaches its updater. This is the R3 worst case |

## Release scope

The **V0.913 Preview** application (Standard and S9 Menu Beta) and the **full Persistent Flash closed-loop workflow**
(`flash-card` + `flash-key` → container 1.51 → container 1.52 → container 1.53 official restore) have been **verified
end-to-end on real DC-G100D V1.5 hardware by the maintainer**, alongside all offline static package checks and
installer state-machine tests. See [developer/TESTPLAN.md](../developer/TESTPLAN.md) for the test matrix.

---

<a id="zh-cn"></a>
# 持久化 Flash 模式

[首页](../README.md) · [首次安装](installation-first-time.md) · [临时 RAM](ram-mode.md) · **持久化 Flash** · [故障排查](troubleshooting.md)

> [!WARNING]
> **风险等级 R3：相机 Flash 会被重写。**写入中断、供电或接触不可靠，或早期启动失败，都可能使相机启动失败。本项目没有经过验证的独立恢复方法。恢复容器仅在相机仍能启动并进入其官方升级器时才有帮助。请使用电量充足的电池和可靠的直连线路。除非持久化的价值值得承担这一风险，否则请优先选择[临时 RAM](ram-mode.md)。

持久化模式安装的是**小型加载器**，而非完整应用程序。NOVA 本身仍保存在 SD 卡上，并加载到 RAM 中。应用更新只会替换卡内文件，不会重写 Flash。

## 安装内容

1. 相机验证器使用本项目的 ECDSA P-256 **公钥**。私钥离线保管，从不出现在本仓库中。
2. 签名容器 **1.51**（`key`）与官方 V1.5 `program` 恰好相差 64 字节，位置在 `0x7B2C32`：即公钥。此阶段尚未安装加载器。
3. 签名容器 **1.52**（`loader`）包含项目公钥，以及当前的 **92 字节 Stage-1**、16 字节路径、16 字节状态和 4 字节挂载钩子。其解密后的 `program` 与官方 V1.5 恰好相差 192 字节。这是唯一一次安装持久化加载器的操作。
4. 每次会挂载 SD 卡的原厂启动过程中，Stage-1 都会调用原有的卷注册，尝试访问 `A:\G100DLDR.BIN`，检查前四个字节是否为 `G100`，使缓存失效，在 `0x05380000` 处最多加载 448 KiB，然后进入应用程序。文件缺失、过短或前缀错误时，都会回退到原厂路径。
5. 签名容器 **1.53**（`restore`）中的全部 37 个官方 V1.5 组件载荷都与原厂逐字节一致。只有容器版本、头部和签名不同。在持久化项目公钥仍受信任时，官方升级器可以写入该容器，恢复官方组件内容及 Panasonic 公钥，并移除项目加载器。

| 包 ID | 存储卡准备 | 容器版本 | `program` 相对官方 V1.5 的差异 | 用途 |
|---|---|---:|---:|---|
| `key` | `flash-card --step key --sd E:\` | 1.51 | 64 B | 首次更新；使持久化 Flash 信任项目签名 |
| `loader` | `flash-card --step loader --sd E:\` | 1.52 | 192 B | 安装 92 字节 Stage-1，应用程序仍留在 SD 卡上 |
| `restore` | `flash-card --step restore --sd E:\` | 1.53 | 0 B | 写回官方组件内容 |

三者都是 MC3231 UPD 容器，每个 105,410,048 字节。哈希和大小固定在 [`installer/flash_manifest.json`](../installer/flash_manifest.json) 中。较旧的 96 字节加载器 `.upd` 文件和历史探测包不属于这条路线。

## 环境要求与已签名资源

- 完成[首次安装](installation-first-time.md)中的 Windows/Python/Zadig 准备工作。本候选版本的安装脚本仅面向 Windows x64。
- **首选方式**：从 **GitHub Release 附件**下载 **`flash-assets-v1.5.zip`** 并直接解压到仓库根目录，三个签名容器会自动落位到 `installer/flash_assets/{key,loader,restore}/G100DV15.bin`（避免 Git LFS 流量限额，也避免直接点 Download ZIP 拿到 130 字节占位文件）。
- SD 卡务必先在**相机内格式化**（确保根目录存在 `DCIM` 文件夹；仅在电脑上格式化的空卡会被 `flash-card` 安全拦截）。
- `python -B installer/g100d_installer.py flash-card` 会在复制前后按清单校验所选包、核心应用和可选包。仅凭文件名并不足以获得信任。
- [`installer/project_public_key.json`](../installer/project_public_key.json) 仅保存公开坐标和 64 字节小端公钥点。它没有签发新固件的能力。其中没有 AES 内容密钥，也没有私有签名标量。
- 电池电量充足；读卡器和 USB 连接可靠；未连接相机传输应用程序；根目录中只应有当前步骤所需的更新文件。请从原厂 V1.5 开始。对于已经修改过的相机，不要重复执行前面的阶段。

## 阶段 1：在 Flash 中启用项目公钥

### 准备 key 卡（仅文件操作）

在仓库根目录下，且存储卡位于 `E:\` 时执行：

```powershell
python -B installer/g100d_installer.py flash-card --step key --sd E:\
```

卡根目录会从 `installer/flash_assets/key/` 获得 `G100DV15.bin`，另加 `G100DLDR.BIN` 和可选的 `NOVALUTS.BIN`。若存在残留的 `NOVA.RUN` 或旧版 `MC3231e.upd`，命令会中止。请安全弹出存储卡。

### 将公钥暂存到 RAM（R2）

必须先在相机的按钮设置中将 G100D 的 **Fn4** 按钮功能指定为 `AF/AE LOCK`，之后才可使用 **Fn4（已设为 AF/AE LOCK）+ WB + DISP** 进入临时服务模式。插入存储卡，连接 USB，等待稳定期倒计时结束，然后运行：

```powershell
python -B installer/g100d_installer.py flash-key
```

该命令**仅为 R2**，采用与 RAM 模式相同的**分两轮断点续传写入（16 + 16 半字，每轮 ≤20 条 USB 命令）**，稳稳落在工程通道安全预算内。它会检查两个 V1.5 版本半字并读取 `0x05232C00` 处的 1 KiB 块：`0x05232C32` 起 64 字节中每个半字都必须等于已知 Panasonic V1.5 原厂公钥或目标项目公钥，遇到任何未知字节或版本锚点不匹配都会在写入前中止。第一轮写完 16 个半字并回读后，**不要拔出电池**，只需拨电源开关 OFF→ON 重进工程模式即可续写剩余 16 个半字并完成整块回读校验。该命令不会调用升级器。

成功之后：

1. 拔下 USB。**不要关机、不要拔出电池，也不要中断本次会话。**暂存在易失 RAM 中的密钥会在断电后丢失。
2. 按 **PLAYBACK**。相机应显示针对 `G100DV15.bin` 的固件更新提示。
3. 在相机上确认。相机上的官方升级器现在执行 R3，写入这 64 字节的公钥变更，然后自行重启。
4. 检查相机能否正常启动，并且仍可拍照和回放。屏幕显示的固件版本预计仍为原厂 V1.5：1.51 是容器头的版本号，`program` 的改动只有 64 字节公钥，程序版本戳保持不变。现在 Flash 信任项目签名；本阶段只负责启用密钥，因此 SD 卡上的加载器/应用程序要到下一阶段才会启动。

如果相机以无效、签名或版本错误为由不接受该包，请停止操作并记录提示信息。一次完整的电源开关循环会重新加载原厂 RAM 密钥。核对相机型号、原厂 V1.5 起点、根目录文件名以及包 SHA-256。如果 `flash-key` 在写入过程中被中断，RAM 中只有部分写入的密钥，并非原厂状态；重试前请完成一次电源开关循环，以重新加载原厂 RAM。

## 阶段 2：在 Flash 中安装 92 字节 SD 加载器

关闭相机电源，取出 SD 卡并将其连接到 PC。沿用同一个卡根目录：

```powershell
python -B installer/g100d_installer.py flash-card --step loader --sd E:\
```

这会将根目录的 `G100DV15.bin` 替换为已校验的 1.52 容器，并写入或保留已校验的核心应用和可选包。从 PC 弹出存储卡，再将其插入相机。

1. 正常开机并进入可回放的状态，然后按 **PLAYBACK**。
2. 相机应提示进行下一次更新。在相机上确认。确认后，相机上的官方升级器执行 R3，写入 Flash 并重启。保持供电、连接线缆和存储卡不动。
3. 重启后，持久化加载器现在能找到 `G100DLDR.BIN`；应出现 NOVA 的启动提示。按住已配置的进入键（默认 `DISP.`）打开菜单。
4. 检查正常拍照/回放；屏幕显示的固件版本预计仍为原厂 V1.5，程序版本戳保持不变。如果原厂相机功能正常，但 NOVA 没有出现，请关机、拔出电池、移除 NOVA 应用程序或存储卡，并回到原厂启动路径。校验存储卡和哈希。

阶段 2 成功后，建议删除 SD 卡根目录的 `G100DV15.bin` 以免日后误触升级提示。日常更新时不要再运行 Flash 安装器，只需替换存储卡上的 `G100DLDR.BIN` 和可选的 `NOVALUTS.BIN`，并保留 `NOVA.CFG`。

## 恢复相机

此流程通过已安装的、信任项目签名的升级器写回官方组件内容。它要求相机能够正常启动并进入其官方更新提示；这**并非**独立的救砖流程。

1. 关闭电源并取出 SD 卡。在 PC 上，将 `G100DLDR.BIN` 从卡根目录移到备份目录。同时移除任何旧的 `MC3231e.upd`。只要其中任一文件仍在，`flash-card` 就会按设计中止。
2. 当存储卡位于 `E:\` 时运行：

   ```powershell
   python -B installer/g100d_installer.py flash-card --step restore --sd E:\
   ```

   仅有通过校验的 1.53 恢复容器会被复制为 `G100DV15.bin`。
3. 插入存储卡，开机，按 **PLAYBACK**，并确认恢复更新。不要中断供电或存储卡连接。
4. 相机重启后，全部 37 个官方组件载荷都已恢复，项目加载器和项目公钥均已移除。正常固件显示仍为原来的 V1.5 级别；1.53 只是容器头版本，并非新的程序版本，程序版本戳保持不变。更新不会擦除 SD 卡中的照片和 `NOVA.CFG`。
5. 恢复 Panasonic 公钥后，今后由项目签名的 Flash 包将不会通过验签。若要稍后重新安装，请从 RAM 的 `flash-key` 阶段重新开始。

## 失败边界

| 状态 | 含义 | 操作 |
|---|---|---|
| 卡上的 NOVA 应用卡死，加载器和原厂早期启动正常 | 应用层故障 | 关机，取出装有 NOVA 的存储卡，重启；加载器应回退到原厂路径 |
| `flash-key` 找不到设备/密钥/版本 | 未发生 Flash 写入 | 检查工程模式、线缆、驱动、原厂 V1.5 锚点；电源开关循环会清除任何部分写入的 RAM 状态 |
| 首次相机更新未被接受，但原厂系统仍可启动 | Flash 内容仍为先前状态 | 不要盲目重复。检查包头的 1.51 是否比原厂的 1.50 版本更高，并核对清单哈希、卡根目录和电池电量；完成一次电源开关循环后谨慎重试一次，否则停止 |
| 第二次更新未被接受，但首次更新后相机仍可正常启动 | 加载器可能尚未写入 | 取出存储卡以使用原厂路径；校验包是否为加载器头 1.52，并核对哈希和根目录内容，同时确认没有残留的 `NOVA.RUN`；若重复失败则停止 |
| 更新中断，加载器/原厂早期启动卡死，相机启动失败 | 对持久化 Flash 的改动不会因取出存储卡而撤销；没有经过验证的独立恢复方法 | 停止盲目反复重试。只有相机仍能进入其升级器时，才能使用恢复包。这是 R3 的最坏情况 |

## 发布范围

**V0.913 Preview** 应用（标准版与 S9 菜单 Beta 版）以及**持久化 Flash 全流程闭环**（`flash-card` + `flash-key` → 1.51 公钥包 → 1.52 加载器包 → 1.53 恢复官方包）均已由项目维护者在 **DC-G100D 原厂 V1.5 实机上完成端到端测试验收**，并全部通过离线静态包校验与安装器状态机测试。详情见 [developer/TESTPLAN.md](../developer/TESTPLAN.md)。

