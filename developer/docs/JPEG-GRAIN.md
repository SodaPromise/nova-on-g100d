# Native JPEG grain notes

**English** · [简体中文](#zh-cn)


Still JPEG development uses two recognized original request paths. NOVA's G100D bridge can request the stock native
grain settings on the private per-photo effect copy. The OEM pipeline remains responsible for processing, encoding and
saving. Offline request tracing does not find a reliable shutter-total or queue-slot key for correlating asynchronous
results; the port therefore uses the native per-request path instead of a separate re-encoding pass.

## Current design

- The v0.908 UI selects film default / Off / Low / Standard / High in Looks → Fine-tune → Grain and texture. The value
  is saved in configuration; runtime activation occurs on film load or explicit grain changes. Film default resolves to
  the current film's recommended value when defined, otherwise Off.
- Only eligible still requests are modified. Existing native grain, recording, expired heartbeat, open menu or an
  incomplete request path falls back to stock. RAW data, video grain and live-view grain are not processed by this
  feature.
- Capture is asynchronous. Earlier worker/request models measured success, processing-error and allocation-failure
  returns. The OEM owns final output; if a native request fails, retention of a photo is not guaranteed. All enabled
  grain levels were confirmed on camera, and the v0.908 control/save/activation path is hardware-accepted.

## Verification

Offline coverage includes a 1,024-case request comparison, 36 parameter-transfer cases and 12 native-task executions
including two 5184×3888 cases; the Windows simulator also covers grain reference values, strength and film defaults.
Those models substitute caches, DMA, some scheduling and final hardware encode/save. The v0.908 application's actual
JPEG grain results have been confirmed on the target camera by the maintainer. Remaining release-package checks concern
the new host installer and Flash packaging, not the grain feature itself.

---

<a id="zh-cn"></a>
# 原生 JPEG 颗粒说明

静态 JPEG 功能开发使用两条已识别的原始请求路径。NOVA 的 G100D 桥接层可以在每张照片私有的效果副本上请求原厂原生颗粒设置。OEM 管线仍负责处理、编码和保存。离线请求跟踪没有找到可用于关联异步结果的可靠快门总计数或队列槽位键；因此，本移植采用原生逐请求路径，而不是单独再进行一次重编码。

## 当前设计

- v0.908 的 UI 可在 Looks → Fine-tune → Grain and texture 中选择胶片默认值／Off／Low／Standard／High。该值保存在配置中；运行时激活发生在胶片加载或显式更改颗粒设置时。胶片默认值会解析为当前胶片的推荐值（若已定义），否则为 Off。
- 仅修改符合条件的静态照片请求。若已有原生颗粒、正在录像、心跳过期、菜单已打开或请求路径不完整，则回退到原厂行为。RAW 数据、视频颗粒和实时取景颗粒不由本功能处理。
- 拍摄是异步的。早期的 worker/请求模型测量了成功、处理错误和分配失败这三类返回结果。最终输出由 OEM 负责；如果原生请求失败，照片是否保留并无保证。所有已启用的颗粒级别均已在相机实机上确认，v0.908 的控制/保存/激活路径也已通过硬件实机验收。

## 验证

离线覆盖包括 1,024 个用例的请求比较、36 个参数传递用例，以及 12 次原生任务执行（其中有两个 5184×3888 用例）；Windows 模拟器还覆盖颗粒参考值、强度和胶片默认值。这些模型对缓存、DMA、部分调度以及最终硬件编码/保存采用替代实现。维护者已在目标相机上确认 v0.908 应用的实际 JPEG 颗粒结果。发布包尚待完成的检查针对新主机端安装器与 Flash 封装，而非颗粒功能本身。

