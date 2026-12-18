# Startup architecture

**English** · [简体中文](#zh-cn)


Upstream GX80/GX85 NOVA keeps a small loader in camera firmware and loads the changing application from SD. NOVAX9
shows the same split on GX9. G100D keeps the two-level model but uses its own firmware addresses and file interface.

## Persistent carrier and RAM bootstrap

The G100D loader is 92 bytes at RAM `0x05275914`, reached from the SD volume-registration call at `0x04C4CB16`. It
first calls the original registration target `0x04C4BEF4`, then reads at most 448 KiB from `A:\G100DLDR.BIN` into
`0x05380000` using the firmware whole-file wrapper at `0x04E2560A`. D-cache is cleaned/invalidated around the transfer;
the file prefix must equal `G100`, then I-cache is invalidated and control enters at `0x05380005`.

The 448 KiB application window lies in an all-`FF` tail of the `program` image. Temporary RAM mode places the same
92-byte loader and support data in a verified RAM cave via the service interface. Persistent Flash mode places the
loader in the signed camera image while keeping the application on SD.

## RAM application entry

The application entry is intentionally small. `g100d_main` runs on the SD-mount thread, performs all-core I-cache and
branch-predictor maintenance, checks whether its ThreadX task already exists, clears `.bss`/`.far`, and creates
`nova_task` with a private 12 KiB stack at priority 150. File I/O and heavier NOVA initialization happen later in that
task.

`task_alive` checks the saved task id against ThreadX TCB magic and the stored function pointer. This distinguishes a
USB-induced card remount (task alive) from a power-switch warm restart that cleared the TCB (spawn again).

## What the 92-byte reload note means

“Stage-1 reloads on each mount” describes the startup design, not a known camera defect:

- On cold boot, Stage-1 loads the application image and calls its entry; no task exists yet, so `g100d_main` creates
  one.
- If the camera mounts/remounts SD while NOVA is already running, Stage-1 runs again. It delegates to the same entry,
  whose first check finds the live `nova_task` in ThreadX data and returns the existing task id instead of creating a
  duplicate.
- The earlier 96-byte prototype skipped the read when saved state looked non-zero. That conflicted with power-switch
  warm restarts where the task had been cleared but stale state could remain. The 92-byte form lets the live ThreadX
  TCB be the authority and keeps cold boot, warm restart and remount on one path.
- The offline Unicorn model exercises empty/invalid fallback, cold start, remount with task alive, warm restart with
  TCB cleared and failure rollback. The actual v0.908 application has additionally been tested and accepted on the
  G100D by the maintainer.

## Runtime safety

`nova_task` waits for LCD framebuffer availability, then applies `NOVA.RUN` crash-loop handling before initializing
NOVA. Hooks are installed only when original bytes match. Failure of a critical hook restores already-installed hooks
and leaves the task idle. A heartbeat watchdog makes runtime hooks pass controls back to stock if the application stops
ticking. The application-level acceptance and remaining installer-package acceptance are tracked in
[`../TESTPLAN.md`](../TESTPLAN.md).

---

<a id="zh-cn"></a>
# 启动架构

上游 GX80/GX85 的 NOVA 在相机固件中保留一个小型加载器，并从 SD 卡加载可替换的应用。NOVAX9 在 GX9 上展示了同样的分层结构。G100D 保留这一两级模型，但使用自身固件地址与文件接口。

## 持久载体与 RAM 引导程序

G100D 加载器长 92 字节，位于 RAM `0x05275914`，由 SD 卡卷注册调用 `0x04C4CB16` 进入。它首先调用原注册目标 `0x04C4BEF4`，随后通过位于 `0x04E2560A` 的固件整文件封装函数，从 `A:\G100DLDR.BIN` 至多读取 448 KiB 到 `0x05380000`。传输时会清理并使 D-cache 失效；文件前缀必须等于 `G100`，之后使 I-cache 失效，控制流进入 `0x05380005`。

448 KiB 的应用窗口位于 `program` 镜像中一段全为 `FF` 的尾部区域。临时 RAM 模式通过服务接口，将同一个 92 字节加载器及支持数据放入经过校验的 RAM cave。持久 Flash 模式将加载器放入带签名的相机镜像，同时将应用保留在 SD 卡上。

## RAM 应用入口

应用入口被有意设计得很小。`g100d_main` 运行在 SD 挂载线程上，对所有核心执行 I-cache 和分支预测器维护，检查其 ThreadX 任务是否已存在，清除 `.bss`/`.far`，并在优先级 150 创建一个拥有 12 KiB 私有栈的 `nova_task`。文件 I/O 和更重的 NOVA 初始化随后在该任务中进行。

`task_alive` 会将保存的任务 id 与 ThreadX TCB magic 及所存函数指针进行核对。这样可以区分 USB 引起的卡重新挂载（任务仍存活）与已清除 TCB 的电源开关热重启（需再次创建任务）。

## 92 字节重载说明的含义

“Stage-1 每次挂载都会重载”描述的是启动设计，并非已知的相机故障：

- 冷启动时，Stage-1 加载应用镜像并调用其入口；此时尚无任务存在，因此 `g100d_main` 会创建一个任务。
- 如果 NOVA 已在运行时相机挂载或重新挂载 SD 卡，Stage-1 会再次运行。它会交给同一个入口处理；该入口的第一项检查会在 ThreadX 数据中发现仍在运行的 `nova_task`，并返回现有任务 id，而不会创建重复任务。
- 更早的 96 字节原型在已保存状态看起来非零时跳过读取。这与电源开关热重启的情形冲突：任务已被清除，但陈旧状态可能仍有残留。92 字节版本让仍在运行的 ThreadX TCB 成为判定依据，并使冷启动、热重启与重新挂载沿用同一条路径。
- 离线 Unicorn 模型覆盖空或无效时的回退、冷启动、任务仍存活时的重新挂载、TCB 被清除后的热重启以及失败回滚。实际的 v0.908 应用还已由维护者在 G100D 上测试并验收。

## 运行时安全

`nova_task` 会等待 LCD 帧缓冲可用，然后在初始化 NOVA 之前应用 `NOVA.RUN` 崩溃循环处理。仅当原始字节匹配时才安装钩子。关键钩子失败时，会恢复已安装的钩子并让任务保持空闲。若应用停止产生节拍，心跳看门狗会让运行时钩子将控制权交还原厂逻辑。应用级验收与安装器包尚待完成的验收，统一记录在 [`../TESTPLAN.md`](../TESTPLAN.md)。

