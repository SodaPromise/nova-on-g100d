# NOVA on G100D · V0.912 Preview（标准版 + S9 菜单 Beta 版）

基于 Panasonic LUMIX DC-G100D（V1.5 / MC3231）的 NOVA 移植与 S9 风格统一中文菜单构建目录。

- **双版本产物**：
  - `standard`（标准版，无 S9 菜单）：短按 `MENU` 始终进入原厂菜单，长按组合键进经典 NOVA；编译期通过 `s9_std_stub.c` 彻底剥离 S9 代码与资源，并配备 **448 槽 / 60 KiB** O(1) 哈希 LRU 中文字库缓存。
  - `cache16`（S9 菜单 Beta 版）：短按 `MENU` 进 Lumix S9 风格中文统一菜单，长按组合键进经典 NOVA；配备 **240 槽 / 33 KiB** O(1) 哈希 LRU 中文字库缓存。
- **发布产物目录（公开仓库）**：[`dist/firmware-v0.912/`](../../dist/firmware-v0.912/)（含两版 `G100DLDR.BIN`、可选 `NOVALUTS.BIN` 与 `dist/SHA256SUMS.txt`）

---

## V0.912 Preview 更新内容（相对 V0.91 Preview）

### 1. 稳定性与 GX85 对齐修复
1. **修复开着 S9 菜单关机热重启卡死**：在 `nova_task` 启动与崩溃循环跳过路径自动还原所有已安装钩子，并改用对齐 32 位原子写补丁。
2. **G100D 原厂真 V-Log L 自动防双重叠加**：自动检测 `0x0865F434` / 自定义格调 `0x0865F43E` 是否处于原厂 V-Log L；若是则跳过模拟 `Standard⁻¹ → V-Log L` 曲线与 `resample_lift` 抬黑，将 V-Log 还原 `.CUB` 1:1 裸套在真 V-Log L 上；在标准等普通格调下仍保留完整模拟转换。
3. **修复胶片架与实时 LUT 直接实时预览不生效**：`enter_peek()` 统一接管 `K_DISP`、`UI_PEEK` 与「实时预览（`Try live`）」按钮，进入实时预览时立即加载当前光标所选胶片、LUT 或「关闭」行；实时 LUT 预览中左右切到「关闭」行也会同步关闭 LUT。
4. **录像状态检测与 4K 照片互斥保护**：`p_recording()` 对接 `evm_recmovr.c` 真实标志；OpenGate 接入双标志 4K 照片模式保护（禁止开启 + 切入时自动关闭并提示）。
5. **修复长按 `Fn1` 呼出 NOVA 按键泄漏**：同步屏蔽 `kbuf[2]` 边沿位；并加固 `.cube` 非对齐读取、`NOVA.CFG` 写入校验与看门狗喂狗保护。

### 2. 固件瘦身与渲染/字库全面提速
- **固件瘦身**：裁剪未用重音拉丁字形/字距与未用图标，图标 4-bit RLE 压缩，测试用 `FARPOOL` 缓冲收拢，`standard` 剥离 S9 模块——**标准版缩减 124.3 KiB（`395 KB → 271 KB`）**，**S9 Beta 缩减 44.3 KiB（`395 KB → 351 KB`）**。
- **字库缓存扩容 + 128 桶 O(1) 哈希 + LRU/热字保护 + 两阶段预热**：彻底消除从胶片页/视频设置/实时 LUT 退回主菜单时的 FIFO 缓存雪崩（字库跨任务 IPC 未命中 `81 / 78 → 0`），并在切屏/输入时先静默预热缺字再写显存（写显存期间 IPC 停顿 `0` 次）。
- **4:3 ARMv7 `uhadd8` 缩放器 + 4 行 L1 流式刷出（`scale43_fast.h`）**：纯通用寄存器整数 SIMD（不碰浮点/NEON），Classic NOVA 每 4 行（`15 KiB < 32 KiB L1`）无锁 `DCCMVAC + dsb sy` 流式刷出消除 32 行块状波纹，S9 菜单保留帧末合并刷出。
- **1.6875 MHz 硬件定时器配速 + 软件渲染热路径提速**：逐位精确 SWAR `blend()`/`fill_span()`（3.2×）、行外提无除法 `can_backdrop()`/`can_stage()`（2.1×）、条带裁剪与 $O(N)$ `ui_wrap()`（6.3×）、8 字 `g_band_hash()`、`BAND_H` 12→24，取消切屏 220ms `tr_on` 黑幕淡入。

---

## 构建与校验

分别构建两个发布目标：
- S9 菜单 Beta 版：`python -X utf8 -B arm.py cache16`
- 标准版（无 S9 菜单）：`python -X utf8 -B arm.py standard`

### ARM 空间与校验（V0.912 Preview）

| 构建版本 | 映像大小 | 普通 BSS | FARPOOL | 字库缓存占用 | 扣缓存后映像余量 | SHA-256 |
|---|---:|---:|---:|---:|---:|---|
| **V0.912 Preview 标准版（无 S9）** (`standard`) | 276,208 | 35,072 | 248,000 | 69,760 (448 槽 / 60 KiB) | 54,272 | `5cf8e0b07c9e115e9988388b49d44da5892cedfbde199ada556c7535da135848` |
| **V0.912 Preview S9 菜单 Beta** (`cache16`) | 356,244 | 39,552 | 249,856 | 38,368 (240 槽 / 33 KiB) | 5,600 | `5ee2501ef69224cb176fa91d31ecb81b7d79df132ecdce08cbb4a67b1c916278` |
