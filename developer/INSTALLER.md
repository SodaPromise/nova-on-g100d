# The G100D installer, for developers

**English** · [简体中文](#zh-cn)


How this repository's two installation routes work, which bytes are trusted, what is verified offline, what has been
hardware-confirmed, and where release assets come from.

The user guide is [docs/installation-first-time.md](../docs/installation-first-time.md). Route references are
[docs/ram-mode.md](../docs/ram-mode.md) and [docs/flash-mode.md](../docs/flash-mode.md). The engine lives in
[`installer/`](../installer/).

---

## 1. Overview

The project is an independent NOVA port for Panasonic DC-G100D, internal model MC3231, stock firmware V1.5. This
candidate exposes one Python entry point, `installer/g100d_installer.py`, with two user-selected routes:

| Route | Host operation | Camera operation | Persistent | Flash written |
|---|---|---|---|---|
| Temporary RAM | Write Stage-1 into verified all-FF program RAM, then patch the SD mount call in RAM | Camera boots stock; Stage-1 loads app | Battery session only | No |
| Persistent Flash | Stage public verifier key in RAM; prepare signed cards | Official updater writes signed key package, then signed loader package | Loader/key survive full power removal | Yes, camera updater performs R3 |

Target host for this candidate: Windows 10/11 x64, Python 3.12 x64. Dependencies are deliberately tiny and pinned:

```text
pyusb==1.3.1
libusb-package==1.0.30.1
```

`service.py` imports PyUSB lazily. Help, `ram-card`, `flash-card`, `verify_flash_assets()` and all offline tests never
open USB. Windows needs a one-time WinUSB binding for `04DA:2370` (Zadig); normal mass storage is `04DA:2372`.

## 2. Repository map

| Path | Responsibility |
|---|---|
| `installer/g100d_installer.py` | CLI, policy gates, RAM state machine, public-key patch, asset verification and SD preparation |
| `installer/service.py` | USB service transport only: `04DA:2370`, vendor frames, read/write primitives |
| `installer/ram_image.py` | Immutable V1.5 address constants, 92 B Thumb blob builder, 62-halfword plan, whitelist, version anchors |
| `installer/project_public_key.json` | ECDSA P-256 public point, little-endian 64-byte form; no private scalar |
| `installer/flash_manifest.json` | Allow-list of package hashes, sizes, container versions, app assets and target filenames |
| `installer/flash_assets/{key,loader,restore}/G100DV15.bin` | Three signed containers (LFS or Release attachments) |
| `installer/tests/test_installer.py` | Hardware-free state-machine and bundled-asset tests |
| `dist/firmware-v0.912/` | Verified core app and optional resource pack copied by card-preparation commands |
| `tools/release/` | Changelog and release checklist; no private signing tool is shipped |

The dev-only source of signed packages, official firmware, decryption material and old research scripts are not in the
public tree. The three already-signed containers are inputs to the host installer, not generated on users' machines.

## 3. USB service transport

`service.py` is a focused version of the G100D engineering transport:

- VID/PID: `04DA:2370`, vendor interface, bulk OUT/IN endpoints discovered dynamically.
- Before each OUT phase: vendor control request `0x40`, index 0; before reads index 1.
- Frame length by class: `0x08→16`, `0x01→1030`, others unused here.
- Checksum is the low byte of the sum of `frame[1:-2]`; last byte zero.
- `0x5C`, class `0x01`: read 1 KiB. Operand `<start><start+1024>`, payload at reply `[4:1028]`.
- `0x9B`, class `0x08`: read halfword at `<addr>`, reply bytes `[4:6]`.
- `0x9C`, class `0x08`: write halfword `<value>` at `<addr>`.

The transport does not choose addresses. `ram_image.py` whitelist and key-patch code own all policy. Service sessions
have a small, variable command budget; callers must create a fresh handle after a power cycle. Exceptions surface as
`ServiceError`/OS errors; the interactive CLI prompts for a new power-switch service session.

## 4. Temporary RAM route

### 4.1 Pinned layout

| Object | Address | Size |
|---|---|---:|
| Ram `program` base | `0x04A80000` | 9,895,936 B decrypted official image |
| Hook | `0x04C4CB16` (`file+0x1CCB16`) | 4 B |
| Stock target | `0x04C4BEF4` | original `bl`, bytes `ff f7 ed f9` |
| Stage-1 cave | `0x05275914..0x0527596F` | 92 B in 148 B all-FF hole |
| Path | `0x05275978..0x05275987` | 16 B `A:\G100DLDR.BIN\0` |
| State | `0x05275990..0x0527599F` | 16 B `{calls, last_rc, magic_seen, entry_ret}` |
| App load destination | `0x05380000..0x053EFFFF` | at most `0x70000` = 448 KiB |
| App `g_state` | `0x053E50C0` | pinned in current ELF and tests |

Stage-1 SHA-256:
`9fe87bf9038f13a1a41645bc4e3bd84799d9a91a09345cc19ca20a175b377b14`.

### 4.2 What Stage-1 does

1. `push {r4,r5,r6,lr}` and call original `0x04C4BEF4` to register the SD volume.
2. Increment `calls` in state at `0x05275990`.
3. D-cache clean/invalidate `0x05380000..+0x70000`, call `readfile(A:\G100DLDR.BIN, 0x05380000, 0x70000)`.
4. Save return; if `< 8`, pop and return to stock path.
5. D-cache maintain, compare first word to `G100` (`0x30303147`); mismatch -> return.
6. Invalidate instruction cache, call `0x05380005` with `calls`, then store return in state `entry_ret`.
7. Pop `{r4,r5,r6,pc}` back to the stock mount caller.

This is the **92-byte** version used by the current public RAM tool and the `loader` container. The earlier 96-byte
variant with a pre-read `entry_ret` guard, and docs describing it, are obsolete. The current design reloads on every
mount and delegates duplicate-task prevention to `g100d_main`'s ThreadX TCB check. The V0.912 application has passed
camera testing with this loading design. Offline models also exercise the mount/remount branches; see
[docs/STARTUP.md](docs/STARTUP.md) for a plain explanation.

### 4.3 Write plan and safety state machine

Expected writes = 62 halfwords = 46 stub + 8 path + 8 state. Hook = 2 halfwords. Whitelist:

- each of the 62 exact planned addresses, aligned, length 2;
- `0x04C4CB16` and `+2`, length 2.

No LUT directory entry or other firmware state is touched by the public tool. Before writing, `inspect_ram` reads cave
1 KiB, hook 1 KiB, and two version halfwords (`0x04B181E2`, `0x04B60000`, both `50 01`). Four commands.

Accepted states:

- hook stock `ff f7 ed f9`: every planned halfword must equal either untouched `FFFF` or its target. This recognizes a
  sequential partial write without accepting unrelated data.
- hook patch `28 f2 fd f6`: all 46 stub and 8 path halfwords must equal targets. State bytes may be runtime-modified.
  Reported installed; no writes.
- any other hook, or patched hook with incomplete stub/path: refuse. Clear RAM by removing the battery.

`advance_ram` writes at most 20 halfwords then reads the cave back once. A full batch consumes 25 commands (4 preflight
+ 20 writes + 1 readback). Progress is 20, 40, 60, 62; four service sessions. Only when all 62 are verified does it
write two hook halfwords and require exact read-back. If Stage-2 is interrupted between halfword writes, the hook can
be partial; full power removal clears it. `restore_ram_hook` checks version anchors, accepts only stock or exact tool
patch, writes original bytes if needed, and verifies. Removing the battery is the main recovery.

The CLI waits 90 seconds before every fresh USB session and sleeps 75 ms between writes by default. Offline tests call
pure functions with zero write delay and assert full-batch command count ≤26. `--settle` user option is documented; the
short hidden write-delay switch exists only for deterministic tests.

## 5. Persistent Flash route

### 5.1 Signed packages

The camera updater performs every R3 write after on-camera confirmation. Host operations are still split:

| ID | Container version | Program plaintext diff vs official V1.5 | What changed |
|---|---:|---:|---|
| `key` | 0x0151 / 1.51 | 64 B | ECDSA public key at file/RAM `0x7B2C32` / `0x05232C32` |
| `loader` | 0x0152 / 1.52 | 192 B | 64 B project public key + 92 B Stage-1 (`0x7F5914`) + 16 B path (`+0x64`) + 16 B state (`+0x7C`) + 4 B hook (`0x1CCB16`) |
| `restore` | 0x0153 / 1.53 | 0 B | All 37 official component payloads restored; only container version/header/signature differ |

Each file is a 105,410,048 B MC3231 UPD container. The manifest fixes:

| ID | SHA-256 |
|---|---|
| key | `362b4721507ff5942ab5aca05cc4f745c601a84008bb4f3abfe4797c36baedc9` |
| loader | `8d80a2acaa9c4469bf7cbf7972d583ffea8ae906e151f5ff186afe8c2eb510cc` |
| restore | `f28827b302a72abb31da747dcfb61c699bc476b236a248bec4dbd70458932a4b` |

Static release audit checked CRC32, container mirror/header, project ECDSA P-256 signatures, component SHA-256 values,
AES-5 decryption against the official program, exact allowed diff ranges, and that the loader's 92 bytes equal
`ram_image.STUB_BYTES`. This audit uses private dev material only to verify outputs; it is not shipped or required to
install.

### 5.2 R2 public-key staging (`flash-key`)

`flash-key` first reads the same two V1.5 version halfwords (`0x04B181E2`, `0x04B60000`; both `50 01`) as the RAM
route, then reads block `0x05232C00`. The current 64 bytes at `0x05232C32` must be one of:

- Panasonic official V1.5 public key, which may be replaced in **RAM only**;
- project public key already staged/loaded, in which case no writes occur.

Unknown bytes or a mismatched version word -> `InstallError`, no writes. For the stock key it writes 32 little-endian
halfwords from `project_public_key.json` using `0x9C`, then reads the whole block and requires exact project key. The
operation uses at most 36 service commands: two version reads, two key-block reads and 32 writes. If interrupted, power
cycle reloads stock RAM; no Flash was written by this command. After successful staging the user must **not** power off
before the camera updater consumes the key. The first signed `key` package writes it persistently. No private scalar is
needed or accepted by the public script.

`project_public_key.json` contains `x_hex`, `y_hex`, and little-endian `x_le32||y_le32`. Its public bytes SHA-256 is
`d4b060b1573916a13955b25c97d780a0f01ad5d2409f5f5dd935a4146102f5a3`. The factory/public official key constant is
public mathematical material and is not a secret.

### 5.3 Card preparation

`flash-card --step ID --sd ROOT`:

1. Checks selected package against manifest. Only that large package is required for the step; RAM route never requires
   them.
2. Resolves the target and requires a top-level `DCIM` directory as a cheap camera-card guard, matching upstream card
   handling. Refuses any root `.upd` update file or stale `NOVA.RUN` for app-bearing stages.
3. Writes each file to a sibling `*.novatmp`, flushes and `fsync`s it, checks size/SHA-256, atomically replaces the fixed
   destination name, then hashes the final destination again. This avoids exposing a truncated install file on the card.
4. For `key` and `loader`, also verifies/copies `dist/.../G100DLDR.BIN` and optional `NOVALUTS.BIN`.
5. For `restore`, copies only `G100DV15.bin` and refuses existing `G100DLDR.BIN`, so the installed loader cannot load
   NOVA while recovery is pending. It does not delete user photos or config.

Routine app updates after Flash install replace SD files only. A restored official component image closes project
signature trust; installing again requires starting the Flash workflow from RAM key staging.

## 6. Tests

```powershell
python -B installer/tests/test_installer.py
```

16 tests: pinned stub/hash/whitelist, public-key-only file, four-session RAM progress and command bound, wrong version
refusal, dirty cave/unknown hook/inconsistent patch refusal before writes, hook restore idempotence, key patch 32
writes/idempotence/version-or-unknown-key refusal with 36-command bound, manifest hash, real temp-directory staging for
key/loader/restore/RAM cards, DCIM card guard, temp-file cleanup, stale marker and restore conflict refusals.
`FakeMemory` is a 3-block byte array emulator of the service calls; it is not a camera driver test.

The V0.912 application has been hardware-tested by the maintainer. The new unified host installer and packaged Flash
update sequence still need hardware acceptance as this exact release package. Offline tests model service timing and
Flash outcomes; [TESTPLAN.md](TESTPLAN.md) tracks those remaining physical checks. No real camera or Flash operation was
performed while producing this candidate package.

## 7. Releasing assets

- Git LFS pattern covers `installer/flash_assets/**/*.bin`. With LFS installed, normal `git add` stores pointers and
  uploads actual objects. Without LFS, GitHub rejects >100 MiB regular blobs; use Release attachments and keep manifest
  paths documented.
- Never commit private keys, key backup JSON, unencrypted official firmware dumps, decrypted components, AES content
  keys, dev `.git` or old Flash builders. The public tree needs only public key/manifest, 92 B stub bytes and the three
  already signed containers.
- Version bumps change package versions/hashes, manifest, app hash/checksums and docs. Preserve existing tags/releases;
  use [the release checklist](../tools/release/RELEASING.md).

---

<a id="zh-cn"></a>
# G100D 安装器：开发者指南

本仓库的两条安装路线如何工作，哪些字节受信任，哪些内容经过离线验证，哪些已获得实机确认，以及发布资产从何而来。

用户指南是 [docs/installation-first-time.md](../docs/installation-first-time.md)。路线参考见 [docs/ram-mode.md](../docs/ram-mode.md) 和 [docs/flash-mode.md](../docs/flash-mode.md)。引擎位于 [`installer/`](../installer/)。

---

## 1. 概述

本项目是针对 Panasonic DC-G100D（内部型号 MC3231，原厂固件 V1.5）的独立 NOVA 移植。本候选版本提供一个 Python 入口 `installer/g100d_installer.py`，包含两条由用户选择的路线：

| 路线 | 主机操作 | 相机操作 | 持久性 | 是否写入 Flash |
|---|---|---|---|---|
| 临时 RAM | 将 Stage-1 写入经校验的全 FF 程序 RAM，然后在 RAM 中修补 SD 挂载调用 | 相机启动原厂固件；Stage-1 加载应用 | 仅在当前电池会话内有效 | 否 |
| 持久 Flash | 将公开验证密钥暂存到 RAM；准备已签名的卡 | 官方更新程序先写入已签名的 key 包，再写入已签名的 loader 包 | loader/key 在完全断电后仍保留 | 是，由相机更新程序执行 R3 写入 |

本候选版本的目标主机：Windows 10/11 x64，Python 3.12 x64。依赖刻意保持精简并固定版本：

```text
pyusb==1.3.1
libusb-package==1.0.30.1
```

`service.py` 延迟导入 PyUSB。帮助、`ram-card`、`flash-card`、`verify_flash_assets()` 以及所有离线测试都不会打开 USB。Windows 需要为 `04DA:2370` 一次性绑定 WinUSB（使用 Zadig）；普通大容量存储设备为 `04DA:2372`。

## 2. 仓库结构

| 路径 | 职责 |
|---|---|
| `installer/g100d_installer.py` | CLI、策略门禁、RAM 状态机、公钥修补、资产校验与 SD 卡准备 |
| `installer/service.py` | 仅负责 USB 服务传输：`04DA:2370`、厂商帧、读写原语 |
| `installer/ram_image.py` | 不可变的 V1.5 地址常量、92 B Thumb blob 构建器、62 半字计划、白名单、版本锚点 |
| `installer/project_public_key.json` | ECDSA P-256 公钥点，小端序 64 字节形式；不含私有标量 |
| `installer/flash_manifest.json` | 包哈希、大小、容器版本、应用资源及目标文件名的允许列表 |
| `installer/flash_assets/{key,loader,restore}/G100DV15.bin` | 三个已签名容器（保存在 LFS 或 Release 附件中） |
| `installer/tests/test_installer.py` | 无硬件的状态机测试与内置资产测试 |
| `dist/firmware-v0.912/` | 经校验的核心应用和可选资源包，由制卡命令复制 |
| `tools/release/` | 变更日志和发布检查清单；不随附私有签名工具 |

已签名包的仅开发用源码、官方固件、解密材料及旧研究脚本均不在公开代码树中。三个已签名容器是主机安装器的输入，并非在用户机器上生成。

## 3. USB 服务传输

`service.py` 是 G100D 工程传输的一个精简专用版本：

- VID/PID：`04DA:2370`，厂商接口，批量 OUT/IN 端点动态发现。
- 每个 OUT 阶段之前：厂商控制请求 `0x40`，索引 0；读取之前索引为 1。
- 按类别划分的帧长度：`0x08→16`、`0x01→1030`，其他类别在此未使用。
- 校验和是 `frame[1:-2]` 各字节之和的低字节；最后一个字节为零。
- `0x5C`，类别 `0x01`：读取 1 KiB。操作数 `<start><start+1024>`，有效载荷位于响应的 `[4:1028]`。
- `0x9B`，类别 `0x08`：读取 `<addr>` 处的半字，响应字节为 `[4:6]`。
- `0x9C`，类别 `0x08`：将半字 `<value>` 写入 `<addr>`。

传输层不选择地址。`ram_image.py` 的白名单和密钥修补代码负责全部策略。服务会话的命令预算较小且会变化；调用方必须在断电重启后创建新句柄。异常以 `ServiceError`/OS 错误的形式呈现；交互式 CLI 会提示用户重新执行电源开关操作，以建立新的服务会话。

## 4. 临时 RAM 路线

### 4.1 固定布局

| 对象 | 地址 | 大小 |
|---|---|---:|
| RAM `program` 基址 | `0x04A80000` | 9,895,936 B 解密后的官方映像 |
| Hook | `0x04C4CB16`（`file+0x1CCB16`） | 4 B |
| 原厂目标 | `0x04C4BEF4` | 原始 `bl`，字节 `ff f7 ed f9` |
| Stage-1 cave | `0x05275914..0x0527596F` | 148 B 全 FF 空洞中的 92 B |
| Path | `0x05275978..0x05275987` | 16 B `A:\G100DLDR.BIN\0` |
| State | `0x05275990..0x0527599F` | 16 B `{calls, last_rc, magic_seen, entry_ret}` |
| 应用加载目标 | `0x05380000..0x053EFFFF` | 最多 `0x70000` = 448 KiB |
| 应用 `g_state` | `0x053E50C0` | 固定于当前 ELF 和测试中 |

Stage-1 SHA-256：
`9fe87bf9038f13a1a41645bc4e3bd84799d9a91a09345cc19ca20a175b377b14`。

### 4.2 Stage-1 的作用

1. `push {r4,r5,r6,lr}`，并调用原始 `0x04C4BEF4` 以注册 SD 卷。
2. 递增 `0x05275990` 处状态中的 `calls`。
3. 对 `0x05380000..+0x70000` 执行 D-cache 清理/失效，调用 `readfile(A:\G100DLDR.BIN, 0x05380000, 0x70000)`。
4. 保存返回值；若 `< 8`，弹出寄存器并返回原厂路径。
5. 维护 D-cache，将第一个字与 `G100`（`0x30303147`）比较；不匹配则返回。
6. 使指令缓存失效，以 `calls` 调用 `0x05380005`，然后将返回值存入状态 `entry_ret`。
7. 弹出 `{r4,r5,r6,pc}`，返回到原厂挂载调用方。

这就是当前公开 RAM 工具和 `loader` 容器使用的 **92 字节**版本。早期带有读取前 `entry_ret` 保护的 96 字节变体及描述该变体的文档均已过时。当前的原生 92 字节设计并非已知故障：它在每次挂载时重新加载，并将防止重复任务的职责交给 `g100d_main` 的 ThreadX TCB 检查。V0.912 应用已采用此加载设计通过相机测试。离线模型也会覆盖挂载/重新挂载分支；通俗说明见 [docs/STARTUP.md](docs/STARTUP.md)。

### 4.3 写入计划与安全状态机

预期写入数 = 62 个半字 = 46（stub）+ 8（path）+ 8（state）。Hook = 2 个半字。白名单：

- 62 个精确计划地址中的每一个，按对齐要求，长度为 2；
- `0x04C4CB16` 和 `+2`，长度为 2。

公开工具不触及任何 LUT 目录项或其他固件状态。写入前，`inspect_ram` 读取 cave 的 1 KiB、hook 的 1 KiB 以及两个版本半字（`0x04B181E2`、`0x04B60000`，两者均为 `50 01`）。共四条命令。

可接受的状态：

- hook 为原厂状态 `ff f7 ed f9`：每个计划半字必须等于未改动的 `FFFF` 或其目标值。这可以识别顺序进行的部分写入，同时不接受无关数据。
- hook 为补丁状态 `28 f2 fd f6`：全部 46 个 stub 半字和 8 个 path 半字必须与目标值一致。状态字节可能已被运行时修改。报告为已安装；不执行写入。
- 任何其他 hook，或 stub/path 不完整的已修补 hook：拒绝。取下电池以清除 RAM。

`advance_ram` 最多写入 20 个半字，然后读回一次 cave。完整的一批消耗 25 条命令（4 条预检 + 20 条写入 + 1 条回读）。进度为 20、40、60、62；共四个服务会话。仅当全部 62 个半字都通过校验后，它才写入两个 hook 半字并要求精确回读。若 Stage-2 在半字写入之间中断，hook 可能处于部分写入状态；完全移除电源会将其清除。`restore_ram_hook` 检查版本锚点，仅接受原厂状态或完全一致的该工具补丁，必要时写回原始字节，并进行校验。取下电池是主要的恢复手段。

CLI 在每次新建 USB 会话前等待 90 秒，默认在写入之间休眠 75 ms。离线测试以零写入延迟调用纯函数，并断言整批命令数 ≤26。用户选项 `--settle` 已有文档说明；简短的隐藏写入延迟开关仅用于确定性测试。

## 5. 持久 Flash 路线

### 5.1 已签名包

相机更新程序在相机上确认后执行所有 R3 写入。主机侧操作仍分拆如下：

| ID | 容器版本（容器头，非相机显示版本） | 与官方 V1.5 相比的程序明文差异 | 变更内容 |
|---|---:|---:|---|
| `key` | 0x0151 / 1.51 | 64 B | 位于文件/RAM `0x7B2C32` / `0x05232C32` 的 ECDSA 公钥 |
| `loader` | 0x0152 / 1.52 | 192 B | 64 B 项目公钥 + 92 B Stage-1（`0x7F5914`）+ 16 B 路径（`+0x64`）+ 16 B 状态（`+0x7C`）+ 4 B hook（`0x1CCB16`） |
| `restore` | 0x0153 / 1.53 | 0 B | 全部 37 个官方组件有效载荷均已恢复；仅容器版本/头部/签名不同 |

每个文件都是一个 105,410,048 B 的 MC3231 UPD 容器。清单固定以下值：

| ID | SHA-256 |
|---|---|
| key | `362b4721507ff5942ab5aca05cc4f745c601a84008bb4f3abfe4797c36baedc9` |
| loader | `8d80a2acaa9c4469bf7cbf7972d583ffea8ae906e151f5ff186afe8c2eb510cc` |
| restore | `f28827b302a72abb31da747dcfb61c699bc476b236a248bec4dbd70458932a4b` |

静态发布审计检查了 CRC32、容器镜像/头部、项目 ECDSA P-256 签名、组件 SHA-256 值、针对官方程序的 AES-5 解密、精确的允许差异范围，以及 loader 的 92 字节是否与 `ram_image.STUB_BYTES` 相等。该审计仅使用私有开发材料来验证输出产物；这些材料不随包分发，安装时也不需要。

### 5.2 R2 公钥暂存（`flash-key`）

`flash-key` 先读取与 RAM 路线相同的两个 V1.5 版本半字（`0x04B181E2`、`0x04B60000`；两者均为 `50 01`），然后读取块 `0x05232C00`。`0x05232C32` 处的当前 64 字节必须是以下之一：

- Panasonic 官方 V1.5 公钥，可在**仅限 RAM** 中替换；
- 已经暂存/加载的项目公钥，此时不执行任何写入。

未知字节或版本字不匹配 → `InstallError`，不执行写入。若为原厂密钥，它使用 `0x9C` 写入来自 `project_public_key.json` 的 32 个小端序半字，然后读取整个块并要求与项目公钥完全一致。该操作最多使用 36 条服务命令：两次版本读取、两次密钥块读取和 32 次写入。若中断，断电重启会重新加载原厂 RAM；此命令未写入 Flash。暂存成功后，在相机更新程序使用该密钥之前，用户**不得**关闭电源。第一个已签名的 `key` 包会将其持久写入。公开脚本不需要也不接受任何私有标量。

`project_public_key.json` 包含 `x_hex`、`y_hex` 以及小端序的 `x_le32||y_le32`。其公开字节的 SHA-256 为 `d4b060b1573916a13955b25c97d780a0f01ad5d2409f5f5dd935a4146102f5a3`。原厂/公开的官方密钥常量属于公开数学材料，并非机密。

### 5.3 制卡

`flash-card --step ID --sd ROOT`：

1. 根据清单检查所选包。该步骤仅需要对应的那个大包；RAM 路线从不需要这些包。
2. 解析目标位置，并要求 SD 卡存在顶层 `DCIM` 目录，作为低成本的相机卡保护检查，与上游卡处理方式一致。对于携带应用的阶段，拒绝任何位于根目录的 `.upd` 更新文件或过期的 `NOVA.RUN`。
3. 将每个文件写入同级 `*.novatmp`，刷新并对其执行 `fsync`，检查大小/SHA-256，以原子方式替换固定的目标文件名，然后再次对最终目标文件计算哈希。这样可避免在卡上暴露被截断的安装文件。
4. 对于 `key` 和 `loader`，还会校验并复制 `dist/.../G100DLDR.BIN` 以及可选的 `NOVALUTS.BIN`。
5. 对于 `restore`，仅复制 `G100DV15.bin`，并拒绝已存在的 `G100DLDR.BIN`，因此在恢复待处理期间，已安装的 loader 无法加载 NOVA。它不会删除用户照片或配置。

完成 Flash 安装后，日常应用更新仅替换 SD 卡文件。恢复后的官方组件映像会关闭项目签名信任；若要再次安装，必须从 RAM 公钥暂存开始重新执行 Flash 流程。

## 6. 测试

```powershell
python -B installer/tests/test_installer.py
```

共 16 项测试：固定的 stub/哈希/白名单；仅包含公钥的文件；四会话 RAM 进度与命令数上限；错误版本拒绝；写入前对脏 cave/未知 hook/不一致补丁的拒绝；hook 恢复幂等性；密钥修补的 32 次写入/幂等性/版本错误或未知密钥拒绝及 两轮断点续传（16+16 半字，每轮 ≤20 条命令）上限；清单哈希；针对 key/loader/restore/RAM 卡使用真实临时目录进行暂存；DCIM 卡保护检查；临时文件清理；过期标记与恢复冲突拒绝。`FakeMemory` 是服务调用的 3 块字节数组模拟器；它并非相机驱动测试。

维护者已实机验收 V0.912 应用及其已实现的全部功能（包括全部视频）。作为此确切发布包，仅新的统一主机安装器与封装后的 Flash 更新序列仍待实机验收。离线测试模拟服务时序与 Flash 结果；[TESTPLAN.md](TESTPLAN.md) 跟踪这些尚待完成的实机检查。制作本候选包期间未执行任何真实相机或 Flash 操作。

## 7. 发布资产

- Git LFS 匹配模式覆盖 `installer/flash_assets/**/*.bin`。安装 LFS 后，正常的 `git add` 会存储指针并上传实际对象。未使用 LFS 时，GitHub 会拒绝大于 100 MiB 的普通 blob；请使用 Release 附件，并继续在文档中记录清单路径。
- 切勿提交私钥、密钥备份 JSON、未加密的官方固件转储、解密后的组件、AES 内容密钥、开发用 `.git` 或旧版 Flash 构建器。公开代码树只需要公钥/清单、92 B stub 字节和三个已签名容器。
- 提升版本号会变更包版本/哈希、清单、应用哈希/校验和及文档。保留现有标签/发布版本；使用[发布检查清单](../tools/release/RELEASING.md)。

