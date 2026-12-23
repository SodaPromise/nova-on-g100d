# Temporary RAM mode

**English** · [简体中文](#zh-cn)


[Home](../README.md) · [First-time installation](installation-first-time.md) · **Temporary RAM** · [Persistent Flash](flash-mode.md) · [Troubleshooting](troubleshooting.md)

Temporary RAM is the **recommended first route**. It writes a small bootstrap and mount hook into volatile memory only.
Removing the battery clears them and returns the camera to stock RAM. Camera Flash is not written.

**Risk tier: R2 (volatile RAM writes only).** Expected worst case is a hung current session or a black screen; remove
all power to recover stock RAM. A half-written RAM hook is also cleared by removing the battery. This route can
still interrupt the current session or card operation if used carelessly.

## What gets written

| Item | RAM address | Size |
|---|---|---:|
| Stage-1 SD loader | `0x05275914..0x0527596F` | 92 B |
| SD path `A:\G100DLDR.BIN` | `0x05275978..0x05275987` | 16 B |
| Stage-1 state | `0x05275990..0x0527599F` | 16 B |
| Mount hook at `0x04C4CB16` | originally `bl 0x04C4BEF4`, replaced with `bl 0x05275914` | 4 B |

Stage-1 and its support data occupy a previously all-`FF` cave in the `program` RAM image. The 62 halfwords are written
by an explicit allow-list; two more halfwords write the hook. No other firmware table, LUT directory, Flash address or
EEPROM is touched. The complete byte image and plan are in [`installer/ram_image.py`](../installer/ram_image.py).

## Supported target

Only **Panasonic DC-G100D / MC3231 / stock firmware V1.5**. Before any write, the installer reads:

- halfwords at `0x04B181E2` and `0x04B60000`, both required to be `0x0150` (`50 01` little-endian);
- the 1 KiB hook block; bytes at `0x04C4CB16` must be the known stock call `ff f7 ed f9`;
- the 1 KiB cave block; every planned stub/path/state halfword must be untouched `0xFFFF` or an exact already-written
  target from this tool.

An unknown version anchor, unexpected hook, or non-blank unknown cave word stops before the first write. An already
installed hook is accepted only when all 46 stub halfwords and all eight path halfwords match the pinned image.

## Requirements

- Windows 10/11 x64, Python 3.12 x64, data-capable USB-C cable, charged battery, camera-formatted SD card.
- `python -m pip install -r installer/requirements.txt` from the repository root (PyUSB 1.3.1 and libusb-package
  1.0.30.1).
- [Zadig](https://zadig.akeo.ie/) for one-time binding of `04DA:2370` to WinUSB. Only that interface; normal storage
  mode is `04DA:2372`.
- A clean card root: back up `NOVA.CFG` if wanted; move old `NOVA.RUN` and old update packages out of the root first.

## Step 1: prepare the card

From the repository root:

```powershell
python -B installer/g100d_installer.py ram-card --sd E:\
```

Replace `E:\` with the SD card root. The command verifies and copies:

| File | Role | SHA-256 |
|---|---|---|
| `G100DLDR.BIN` | V0.912 core application, 276,208 B | `5cf8e0b07c9e115e9988388b49d44da5892cedfbde199ada556c7535da135848` |
| `NOVALUTS.BIN` | optional 326-record LUT pack, 721,120 B | `bd14acf9eec5be24b6e6ba1f49c0d7b253ea66fe0b229aa640fe01d9875343a8` |

Source and destination hashes are checked. Existing `NOVA.CFG` is left alone. The command refuses if `NOVA.RUN`
exists because a stale `starting` marker could deliberately skip the first app start. This command is file-only and
does not require the three large Flash packages. Like upstream NOVA's card helper, the target root must contain a
`DCIM` directory, a guard against passing an ordinary folder by mistake. Each file is fsynced to a temporary sibling,
hash-checked, then atomically renamed into place.

## Step 2: enter temporary service mode

**Before using the key combination, assign the G100D Fn4 button function to `AF/AE LOCK` in the camera's button
settings.** The engineering entry depends on that assignment.

1. Power camera OFF with battery and SD inserted.
2. Hold **Fn4 (assigned to AF/AE LOCK) + WB + DISP** and switch power ON. Release when the engineering screen appears.
3. Connect USB directly to the computer; install/check WinUSB for `04DA:2370` with Zadig if not already done.

## Step 3: run the installer

```powershell
python -B installer/g100d_installer.py ram
```

Press Enter at the readiness prompt. Before each fresh USB session the script prints a countdown and waits **90
seconds**. Keep the camera powered and connected. If the session budget ends early, the tool reports what happened and
prompts for a power-switch restart into service mode.

| Session | Work in RAM | Read-back progress |
|---:|---|---:|
| 1 | read-only preflight; write first 20 halfwords | 20/62 |
| 2 | power-switch restart, re-enter service mode; write next 20 | 40/62 |
| 3 | same; write next 20 | 60/62 |
| 4 | same; write final 2 halfwords, then the 2-halfword hook in this session | 62/62 + hook verified |

A full batch uses 25 service commands: four read-only checks, 20 writes and one 1 KiB read-back. The final session is
smaller. The older service-channel research observed budgets as low as tens of commands and recommended a long settle
period; do not shorten the wait to rush through sessions.

During retries, do **not** remove the battery. Removing it loses RAM progress, although any Flash and card files
remain untouched. Power-switch OFF→ON, hold the same three keys to enter service mode again, and rerun the command if
needed. Already-written halfwords are accepted as a prefix state and skipped. A wrong value or foreign data causes a
stop, not a blind overwrite.

## Success criteria and first start

The script ends with `RAM installation and read-back verification complete`. Then:

1. Unplug USB.
2. Power-switch **OFF → ON** without removing the battery.
3. Stock boot mounts SD, Stage-1 reads `A:\G100DLDR.BIN`, sees a valid `G100` prefix and enters NOVA. The NOVA startup
   prompt should appear.
4. Hold the configured entry key (default `DISP.`, threshold about 550 ms) to open the menu. Check stock live view,
   exit the menu, capture a JPEG and enter playback.
5. The RAM hook remains until full power removal. Removing the battery clears it; NOVA then disappears until the
   next activation. `NOVA.CFG` and card assets remain.

Verify settings save by changing a harmless option, exiting and letting the idle save run; `NOVA.CFG`/`NOVA.NEW` should
appear on the card. The first boot is expected to write `NOVA.RUN` starting/ready markers.

## Status and undo

```powershell
python -B installer/g100d_installer.py ram --status
python -B installer/g100d_installer.py ram --restore-hook
```

- `--status` is read-only. It reports the V1.5 anchor state, whether the hook is stock or this tool's patch, and
  `progress/62`. After a battery pull it should show the stock hook and `0/62`.
- `--restore-hook` first checks the version anchors, reads the hook, accepts only stock or this tool's exact patch, writes
  original `ff f7 ed f9` back if needed, and verifies. It is idempotent. The cave may remain populated but without the
  hook it is not executed.
- Removing the battery remains the simplest and most complete recovery.

## Failure handling

| Screen / symptom | Meaning and action |
|---|---|
| `04DA:2370 not found` | Not in service mode, bad cable/port, or WinUSB not bound. Camera should show engineering mode; normal transfer mode is 2372. |
| `firmware anchor ... expected 5001` | Body/RAM is not the supported stock V1.5 layout. Nothing was written. Remove all power; if still rejected, stop. |
| `mount point ... neither stock nor this tool's patch` | Unknown or partially written hook. Remove the battery to clear RAM; do not write over an unknown state. |
| `non-blank unknown cave word` / `unknown verifier key` | Refused before writing. Clear RAM by removing the battery and retry from stock. |
| USB timeout during a batch | Written halfwords persist. Keep battery installed; power-switch OFF→ON into service mode and rerun `ram`. |
| Interrupted between the two hook halfword writes | Hook may be partial and the next boot may hang; remove the battery to clear all temporary state, then retry on a fresh session. |
| Installed but black screen/hang before menu | Power down, remove the battery, remove NOVA card, restart stock. Verify card BIN hash/format. Do not repeatedly boot a bad app. |
| NOVA gone after battery removal | Expected. Run `ram` again; settings and card files persist. |
| App starts but features misbehave | Use [Troubleshooting](troubleshooting.md); the V0.912 application is hardware-tested, so record the route/step and reproducible behaviour for diagnosis. |

## Validation scope

The unified installer passes 16 offline tests, including four-session read-back/resume, maximum command count, refusal
on wrong firmware/dirty RAM/unknown hook/unknown key, idempotent hook restore, public-key patch, card preparation and
real asset hashes. The existing Unicorn ARM model separately passes 12/12 branches for stock/error fallback, cold
start, power-switch restart, USB remount task-alive handling, watchdog and recovery paths.

The V0.912 application is hardware-tested. The **new unified host installer** is the part whose 16 tests use a
simulated transport; its physical 90-second settle periods, four-session progress/resume and removal-of-battery recovery
belong to [the installer acceptance checklist](../developer/TESTPLAN.md).

---

<a id="zh-cn"></a>
# 临时 RAM 模式

[首页](../README.md) · [首次安装](installation-first-time.md) · **临时 RAM** · [持久化 Flash](flash-mode.md) · [故障排查](troubleshooting.md)

临时 RAM 是**推荐的首选路线**。它只将一个小型引导程序和挂载钩子写入易失 RAM。
拔出电池会清除它们，让相机恢复原厂 RAM。相机 Flash 不会写入。

**风险等级：R2（仅写入易失 RAM）。**预计最坏情况是当前会话卡死或黑屏；断开所有电源即可恢复原厂 RAM。写入一半的 RAM 钩子也会在拔出电池后被清除。若操作不慎，这条路线仍可能中断当前会话或存储卡操作。

## 写入内容

| 项目 | RAM 地址 | 大小 |
|---|---|---:|
| Stage-1 SD 加载器 | `0x05275914..0x0527596F` | 92 B |
| SD 路径 `A:\G100DLDR.BIN` | `0x05275978..0x05275987` | 16 B |
| Stage-1 状态 | `0x05275990..0x0527599F` | 16 B |
| 位于 `0x04C4CB16` 的挂载钩子 | 原为 `bl 0x04C4BEF4`，替换为 `bl 0x05275914` | 4 B |

Stage-1 及其支撑数据占用 `program` RAM 映像中一块原先全部为 `FF` 的空洞区。62 个半字由一份显式允许列表控制写入；另外两个半字用于写入钩子。其他任何固件表、LUT 目录、Flash 地址或 EEPROM 均不会被触及。完整字节映像和写入计划见 [`installer/ram_image.py`](../installer/ram_image.py)。

## 支持的目标

仅支持 **Panasonic DC-G100D / MC3231 / 原厂固件 V1.5**。任何写入之前，安装器会读取：

- 位于 `0x04B181E2` 和 `0x04B60000` 的半字，两者均须为 `0x0150`（小端序 `50 01`）；
- 1 KiB 钩子块；`0x04C4CB16` 处的字节必须是已知的原厂调用 `ff f7 ed f9`；
- 1 KiB 空洞块；计划写入的每个存根、路径或状态半字，要么是尚未动过的 `0xFFFF`，要么与本工具此前已写入的目标值完全一致。

遇到未知的版本锚点、意外的钩子，或空洞中未知的非空白字时，安装器会在首次写入前停止。仅当全部 46 个存根半字和全部 8 个路径半字都与固定映像匹配时，才会接受已安装的钩子。

## 环境要求

- Windows 10/11 x64、Python 3.12 x64、支持数据传输的 USB-C 线缆、电量充足的电池、经相机格式化的 SD 卡。
- 在仓库根目录执行 `python -m pip install -r installer/requirements.txt`（PyUSB 1.3.1 和 libusb-package 1.0.30.1）。
- [Zadig](https://zadig.akeo.ie/)：用于一次性将 `04DA:2370` 绑定到 WinUSB。仅绑定该接口；普通存储模式为 `04DA:2372`。
- 干净的卡根目录：如有需要，先备份 `NOVA.CFG`；先将旧的 `NOVA.RUN` 和旧更新包移出根目录。

## 步骤 1：准备存储卡

在仓库根目录执行：

```powershell
python -B installer/g100d_installer.py ram-card --sd E:\
```

将 `E:\` 替换为 SD 卡根目录。该命令会校验并复制：

| 文件 | 作用 | SHA-256 |
|---|---|---|
| `G100DLDR.BIN` | V0.912 核心应用程序，276,208 B | `5cf8e0b07c9e115e9988388b49d44da5892cedfbde199ada556c7535da135848` |
| `NOVALUTS.BIN` | 可选的 326 条记录 LUT 包，721,120 B | `bd14acf9eec5be24b6e6ba1f49c0d7b253ea66fe0b229aa640fe01d9875343a8` |

源文件和目标文件的哈希都会校验。已有的 `NOVA.CFG` 会保持原样。如果存在 `NOVA.RUN`，命令会中止，因为残留的 `starting` 标记可能有意跳过应用的首次启动。该命令仅操作文件，不需要三个大型 Flash 包。与上游 NOVA 的存储卡辅助工具一样，目标根目录中必须有 `DCIM` 目录，以防误把一个普通文件夹当作存储卡根目录。每个文件都会先对一个同级临时文件执行 fsync，经哈希校验后，再通过原子重命名移到最终位置。

## 步骤 2：进入临时服务模式

**使用该按键组合前，必须先在相机的按钮设置中将 G100D 的 Fn4 按钮功能指定为 `AF/AE LOCK`。**该工程入口依赖这一功能分配。只有完成该设置后，才可按住 **Fn4（已设为 AF/AE LOCK）+ WB + DISP** 进入工程模式。

1. 在装有电池和 SD 卡的状态下，将相机电源开关拨至 OFF。
2. 按住 **Fn4（已设为 AF/AE LOCK）+ WB + DISP**，同时将电源开关拨至 ON。工程画面出现后松开。
3. 将 USB 直接连接到计算机；如尚未完成，用 Zadig 为 `04DA:2370` 安装或检查 WinUSB 驱动。

## 步骤 3：运行安装器

```powershell
python -B installer/g100d_installer.py ram
```

在就绪提示处按 Enter。每次新的 USB 会话开始前，脚本都会打印倒计时并等待 **90 秒**。保持相机通电并保持连接。如果会话预算提前耗尽，工具会报告发生了什么，并提示通过电源开关重启后重新进入服务模式。

| 会话 | RAM 中的工作 | 回读进度 |
|---:|---|---:|
| 1 | 只读预检；写入前 20 个半字 | 20/62 |
| 2 | 拨动电源开关重启，重新进入服务模式；再写入 20 个 | 40/62 |
| 3 | 同上；再写入 20 个 | 60/62 |
| 4 | 同上；写入最后 2 个半字，然后在本次会话中写入由 2 个半字组成的钩子 | 62/62 + 钩子已验证 |

一个完整批次使用 25 条服务命令：四次只读检查、20 次写入和一次 1 KiB 回读。最后一个会话的工作量较小。较早的服务通道研究观察到预算低至数十条命令，并建议留出较长的稳定等待期；不要为了赶进度而缩短等待时间。

重试期间，**不要拔出电池**。拔出电池会丢失 RAM 进度，不过 Flash 和卡内文件均保持原样。将电源开关拨到 OFF→ON，按住同样的三个键再次进入服务模式，必要时重新运行该命令。已经写入的半字会作为前缀状态被接受并跳过。遇到错误的值或外来数据时，工具会停止，不会盲目覆盖。

## 成功标准与首次启动

脚本以 `RAM installation and read-back verification complete` 结束。随后：

1. 拔下 USB。
2. **不要拔出电池**，将电源开关拨到 **OFF → ON**。
3. 原厂启动流程挂载 SD 卡，Stage-1 读取 `A:\G100DLDR.BIN`，识别到有效的 `G100` 前缀后进入 NOVA。应出现 NOVA 启动提示。
4. 按住已配置的进入键（默认 `DISP.`，阈值约 550 ms）打开菜单。检查原厂实时取景，退出菜单，拍摄一张 JPEG 照片并进入回放。
5. RAM 钩子会一直保留到彻底断电。拔出电池会将其清除，此后 NOVA 会消失，直到下次激活。`NOVA.CFG` 和卡内资源仍会保留。

通过更改一个无害的选项来验证设置能够保存：退出后让空闲自动保存运行；卡上应出现 `NOVA.CFG`/`NOVA.NEW`。首次启动预计会写入 `NOVA.RUN` 的 `starting`/`ready` 标记。

## 状态查询与撤销

```powershell
python -B installer/g100d_installer.py ram --status
python -B installer/g100d_installer.py ram --restore-hook
```

- `--status` 为只读。它会报告 V1.5 锚点状态、钩子属于原厂调用还是本工具的补丁，以及 `progress/62`。拔出电池后，应显示原厂钩子和 `0/62`。
- `--restore-hook` 会先检查版本锚点、读取钩子，仅接受原厂值或本工具的确切补丁，必要时写回原始的 `ff f7 ed f9`，然后进行验证。该操作是幂等的。空洞区可能仍有数据，但只要缺少该钩子，其中的代码就不会被执行。
- 拔出电池仍是最简单、最彻底的恢复方式。

## 故障处理

| 屏幕现象 / 症状 | 含义与操作 |
|---|---|
| `04DA:2370 not found` | 未处于服务模式、线缆或端口不良，或 WinUSB 尚未绑定。相机应显示工程模式；普通传输模式为 2372。 |
| `firmware anchor ... expected 5001` | 机身/RAM 布局并非受支持的原厂 V1.5 布局。未写入任何内容。断开所有电源；若仍未被接受，则停止操作。 |
| `mount point ... neither stock nor this tool's patch` | 未知或写入不完整的钩子。拔出电池以清除 RAM；切勿覆盖未知状态。 |
| `non-blank unknown cave word` / `unknown verifier key` | 写入前即中止。拔出电池以清除 RAM，并从原厂状态重新尝试。 |
| 批次处理期间 USB 超时 | 已写入的半字会保留。不要拔出电池；将电源开关从 OFF→ON 进入服务模式，然后重新运行 `ram`。 |
| 两次钩子半字写入之间被中断 | 钩子可能只写入一部分，下一次启动可能卡死；拔出电池以清除全部临时状态，然后在全新会话中重试。 |
| 已安装，但菜单出现前黑屏或卡死 | 关机，拔出电池，取出 NOVA 存储卡，重启原厂系统。校验卡内 BIN 的哈希和格式。不要反复启动有问题的应用。 |
| 拔出电池后 NOVA 消失 | 符合预期。再次运行 `ram`；设置和卡内文件会保留。 |
| 应用能够启动，但功能表现异常 | 使用[故障排查](troubleshooting.md)；V0.912 应用程序已通过实机验收，因此请记录所用路线/步骤以及可复现的行为，以供诊断。 |

## 验证范围

统一安装器通过 16 项离线测试，包括四会话回读/断点续跑、命令数上限、遇到错误固件、脏 RAM、未知钩子或未知密钥时中止、钩子恢复幂等性、公钥补丁、存储卡准备以及真实资源哈希。现有的 Unicorn ARM 模型另行通过 12/12 条分支，覆盖原厂/错误回退、冷启动、电源开关重启、USB 重新挂载时的任务保活处理、看门狗及恢复路径。

V0.912 应用程序已通过实机验收；仅**新的统一主机端安装器**尚待实机验收，其 16 项测试使用模拟传输。实际的 90 秒稳定等待期、四会话进度/续跑以及拔出电池后的恢复，属于[安装器验收清单](../developer/TESTPLAN.md)的验收范围。
