# battery-47 · PLQ110 原厂 FCC 请求与硬件状态

## Android 请求链

同机原厂 Android 的运行设备树把有线充电指向虚拟 Buck，虚拟 Buck 的主子设备是 `pm8550_charger`。对照 `oplus_chg_v2.ko` 的反编译结果，FCC 经 `oplus_chg_vb_set_fcc`、功能 ID `0xcf` 和 `oplus_chg_8350_buck_get_func` 到达 `oplus_chg_8350_set_fcc`。非 SOCCP 请求用 owner `32778`、opcode `0x31`、属性 `10`，值以 µA 为单位。HakiOS 使用同一编码。

`oplus_chg_vb_hardware_init` 检查设备树子设备功能表是否声明 `0xe7`。本机所选子设备的功能组缺少该项。HAL 实现中存在 `hardware_init`，不能据此认定虚拟 Buck 会转发这个调用。原厂 `USER_VOTER` 单独来自 `comm` 的 item 5 和 6，对应输出禁充和输入挂起。固件报告的输出使能或限流值没有携带投票来源。[原厂 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8450-L8512) · [原厂用户投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L2522-L2548)

## ADSP 读写链

核对本地 58 个 ADSP 容器成员与同机 Android 文件的 SHA-256。原厂 `charger-ulog-glink.ko` 的读取协议和日志确认正在运行 `scpqchg2s_extfg_r1` 双电芯分支。用 Hexagon 原始指令复核关键返回路径。

| 固件位置 | 实际行为 |
| --- | --- |
| `0x60049534` → `0x6006f180` → `0x60095b10` | FCC SET 先将 µA 换算为 mA，再经双电芯分支的技术驱动回调处理。 |
| `0x600963f4` | 属性 10 的 GET 读取聚合项 2 并乘 1000。这个值没有直接读取 CHGR 电流寄存器。 |
| `0x6008efc0` | `charger_config` 独立提交 FCC/FV 聚合项。部分路径根据平台配置进一步调用硬件接口。 |

因此，SET 应答、FCC 属性读回、CHGR 进入恒流和量计给出的电池净电流需要分别核对。`battery-46` 以 6500 mA 属性值和 600 mA AP 目标比较，反复触发完整启动事务，每次从关闭输出开始。另一路在输出属性为 `0` 时误投用户暂停。本轮修正了两个可以从源码直接确认的问题。[battery-46 基线](../progress/battery-46.md) · [battery-47 验证](../progress/battery-47.md)

## ADC5 槽位

核对同机 `qcom-spmi-adc5-gen3.ko`，并用原厂 Android 的 SPMI 跟踪确认 SDAM0 slot 0 的即时转换、IRQ、EOC、结果读取和清除顺序。HakiOS 的超时样本显示 mailbox 空闲、EOC 和错误位均为零，父 IRQ 未屏蔽。`battery-47` 捕获了超时后双路温感恢复，支持 `battery-46` 的槽位恢复路径。首个完成事件丢失的位置仍待确认。[OnePlus ADC5 源码](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c) · [槽位恢复实现](../progress/battery-46.md#adc5-即时槽位)
