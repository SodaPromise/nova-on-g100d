# Imaging and video notes

**English** · [简体中文](#zh-cn)


## Colour and Live LUT

Live LUT uses a packed 9×9×9 table. The PC regression covers 17³ and 33³ card-LUT conversion, cache behaviour,
`TEALORNG.CUB`, the 326-record optional pack and malformed input rejection. 65³ requires 53,736 bytes under the upstream
workspace formula; the current camera allocation is 34,560 bytes and is rejected. Six-bit LUT nodes describe table
precision, not camera sensor bit depth. Host conversion, in-camera file recognition and the final packed hardware
format are separate stages.

Film white balance is combined into the final colour table before the camera output stage. In PC colour regression, 19
of 96 styles change with Film WB enabled, matching styles with a defined upstream WB shift; manual adjustments still
layer. Film rendering, Film WB, tone/mixer and full-resolution JPEG colour have been tested on camera with v0.908.

## Open Gate and recording

Open Gate uses the IMX272 high-resolution 4:3 readout mode, a 3968×2976 sensor window, the exact 4:3 capture window,
ISP geometry, YUV allocator and encoder tables, producing oversampled 3328×2496 MP4 with AAC for 4K 24p/25p/30p.
After toggling Open Gate, passing through playback or half-pressing the shutter reinitializes sensor/ISP.

The v0.908 video implementation is hardware-accepted by the maintainer. That includes Open Gate capture and in-camera
playback, FHD/4K bitrate choices, recording-limit removal and Synchro Scan. The PC regression separately checks table
guards, recording-state refusal and rollback so future changes can be verified before another camera run.

## Synchro Scan

Synchro Scan maps a requested shutter frequency to exposure line timing. It supports 24.0–1000.0 Hz in 0.1 Hz steps in
video M/S modes, disables frequency editing unless enabled, refuses changes during recording and rolls back a failed
tune. v0.908 permits contextual DISP preview of Frequency only while Synchro Scan is active. Actual flicker suppression
has been accepted on camera; when reporting a problem, include the light type, its frequency, the NOVA setting and a
short clip showing the banding.

---

<a id="zh-cn"></a>
# 成像与视频说明

## 色彩与 Live LUT

Live LUT 使用打包的 9×9×9 表。PC 回归测试覆盖 17³ 与 33³ 卡上 LUT 转换、缓存行为、`TEALORNG.CUB`、含 326 条记录的可选包以及对畸形输入的拦截。按上游工作区公式，65³ 需要 53,736 字节；当前相机分配的空间为 34,560 字节，因此这类输入会被拦截。六位 LUT 节点描述的是表精度，而非相机传感器位深。主机端转换、机内文件识别与最终硬件打包格式属于彼此独立的阶段。

胶片白平衡会在相机输出阶段之前合并进最终色彩表。在 PC 色彩回归测试中，启用 Film WB 后，96 种风格里有 19 种会发生变化，与上游定义了 WB 偏移的风格相对应；手动调整仍会叠加生效。胶片渲染、Film WB、色调/色彩混合器以及全分辨率 JPEG 色彩已在运行 v0.908 的相机上测试并通过验收。

## Open Gate 与录像

Open Gate 使用 IMX272 的高分辨率 4:3 读出模式、3968×2976 传感器窗口、精确的 4:3 捕获窗口、ISP 几何参数、YUV 分配器和编码器表，为 4K 24p/25p/30p 生成经过超采样的 3328×2496 MP4（含 AAC 音频）。切换 Open Gate 后，经过回放流程或半按快门会重新初始化传感器/ISP。

v0.908 的视频实现已由维护者通过硬件实机验收。其中包括 Open Gate 拍摄与机内回放、FHD/4K 码率选择、解除录制限制以及 Synchro Scan。PC 回归测试则单独检查表保护、录制状态下的变更拦截与回滚，以便未来改动在再次上机前得到验证。

## Synchro Scan

Synchro Scan 将请求的快门频率映射为曝光行时序。在视频 M/S 模式下，它支持 24.0–1000.0 Hz，步进为 0.1 Hz；Synchro Scan 未启用时，Frequency 编辑处于禁用状态；录制期间会拦截变更；调谐失败时会回滚。v0.908 仅在 Synchro Scan 激活期间允许使用上下文相关的 DISP 预览来查看 Frequency。实际频闪抑制效果已在相机实机上通过验收；报告问题时，请附上光源类型、其频率、NOVA 设置以及一段显示条纹的短视频。

