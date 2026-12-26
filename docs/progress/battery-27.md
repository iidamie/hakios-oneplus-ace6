# battery-27 · PLQ110 USB 适配器类型与输入遥测

本轮继续开发电池驱动的供电和充电链路。电池健康详情的恢复条件保留在 [battery-26](battery-26.md)。

- 原厂 PLQ110 的 `oplus_chg_8350_get_charger_type()` 在非 SOCCP 路径按 `POWER_SUPPLY_PROP_USB_TYPE` 查询属性表。设备模块 `usb_prop_map` 的第 7 项返回该属性，第 6 项为空。Ace 6 改用只读 `USB_ADAP_TYPE`，PMIC GLINK opcode 保持为 `0x32`。[OnePlus 查询实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8833-L8900) · [属性定义](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.h#L325-L338)
- K90 和旧 Ace 6 实现使用即时 USB 电压和电流生成 `AdapterDetails.Watts`。Ace 6 现在用独立 IORegistry 属性发布测得的 VBUS、IBUS 和输入功率。功率仅在同轮电压和电流都有有效值时发布。确认拔出或样本失效后移除相应字段。适配器字典继续发布类型，额定和协商能力需另有实际来源。[K90 发布实现](https://github.com/iola1999/hackios-xnu-kernel/blob/9c4ad31/xnu/files/iokit/Kernel/AnnibaleBattery.cpp#L229-L260) · [Apple 适配器瓦数字段](https://developer.apple.com/documentation/iokit/kiopspoweradapterwattskey)
- 可选 VBUS、IBUS 或适配器类型 GET 无回复时，先关闭并重开无事务 ID 的 PMIC 通道，再暂缓该字段，继续以独立 GET 确认供电及其他可用状态。该字段十秒后可重试，确认一次新的插拔后可立即重试。USB 通知在取回在途响应期间到达时，也重新确认输入，避免把旧连接的详情发布给新连接。

## 验证

Clang 与 GCC 的 ASan/UBSan 宿主回归覆盖属性索引、旧索引响应拒收、PMIC GLINK、在途插拔、可选 GET 超时后的状态恢复、缺失与实测零值区分，以及 IOKit 字段更新和移除。

23G90 内核完成 101 个单元编译及链接。PLQ110 通过 RAM 载荷启动，复用 System03、Boot、Stage1 和已核对摘要的 Wi-Fi 对象。Windows 和 WSL 的载荷回读通过，核对展开命令行为 1021 字节，并保留手动返回。USB 双向各 64 KiB 校验通过，Wi-Fi 成功关联。

| 真机项目 | 结果 |
| --- | --- |
| 适配器类型和输入遥测 | Android 在同一电脑 USB 口报告 SDP、4.881 V 和 491 mA。iOS 识别为 SDP，重插后观测到 4.905 V、497 mA 和 2.437 W。 |
| USB 拔插 | 拔下及插回时，IORegistry 的外部供电状态和 IOPS 的供电类型一同完成 `1 → 0 → 1`。观察器没有物理插拔时间戳。 |
| 双电芯和整包容量 | 两路 Qmax 为 3603 和 3610 mAh，整包为 3603 mAh，与 Android 的整包读数一致。学习满充容量为 3191 mAh，SOC 为 91%。 |
| 实际充电状态 | 同一 SDP 输入下 Android 启动前报告 `Charging`，iOS 模式 5 报告 `Discharging`，该阶段电量计记录了净放电样本。两次采样属于不同系统会话，充电管理策略的等价性仍待核对。 |
| 返回 Android | 宿主归档 25 份 CRC 校验的控制台快照。Android 完成启动，原厂 `sn28z729-battery` 重新绑定。 |

拔下时保留了供电切换事件，未保留同一时刻的适配器详情快照。字段移除由宿主 IOKit 回归覆盖。下一阶段核对其他适配器类型、原厂充电策略状态来源，以及实际出现的充电、暂停和充满状态。[原厂充电状态链](../analysis/battery-11.md) · [CDP 真机记录](battery-16.md)
