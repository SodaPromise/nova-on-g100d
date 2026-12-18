# Battery interface notes

**English** · [简体中文](#zh-cn)


The stock G100D display chain reads ADC samples or cached averages, applies calibration/averaging/hysteresis and maps
the result to reporting levels. The G100D port exposes five meaningful levels: 100%, 75%, 50%, 20% and 5%. Special
status values such as 200 have no percentage meaning and are not shown as a continuous percentage. The simulator fixes
75% for layout screenshots.

Offline research inspected the normal display path, PTP battery properties and remote `getstate` fields. A pair of
internal halfwords can look like arbitrary numbers to a formatter, which does not establish a continuous
state-of-charge source. No verified 1% fuel-gauge interface was established for this port.

The five-step display is intentional, not missing lookup values. It follows the stock indicator's reporting levels and
is part of the hardware-tested v0.908 application.

---

<a id="zh-cn"></a>
# 电池接口说明

原厂 G100D 显示链读取 ADC 采样值或缓存平均值，执行校准/平均/迟滞处理，再将结果映射到上报级别。G100D 移植提供五个有意义的级别：100%、75%、50%、20% 和 5%。诸如 200 之类的特殊状态值没有百分比含义，也不会显示为连续百分比。模拟器为布局截图固定使用 75%。

离线研究检查了正常显示路径、PTP 电池属性和远程 `getstate` 字段。两个内部半字在格式化器看来可能像任意数值，但这并不足以证明存在连续的荷电状态数据源。本移植未确立任何经过验证的 1% 电量计接口。

五级显示是有意设计，并非缺少查找表值。它遵循原厂指示器的上报级别，属于已在实机测试并验收的 v0.908 应用的一部分。

