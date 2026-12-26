# battery-29 · PLQ110 原厂有线充电启动链

本轮复核 [battery-28](../progress/battery-28.md) 中相同电脑 SDP 口的状态差异。Android 返回后的启动记录和本轮原厂样本均来自同一台 PLQ110。

## 23G90 真机读回

HakiOS 的 PLQ110 路径读取原厂充电接口并发布硬件状态，尚未接入原厂 AP 侧的有线充电初始化和运行时投票。实机确认这一轮的直接原因是充电输出保持禁用，固件 `BATT_CHG_EN` 读回为 `0`，硬件 CHGR 同时处在禁用阶段。原厂对照处于输出使能、恒流阶段。

| 项目 | Android 原厂 | HakiOS 23G90 |
| --- | --- | --- |
| 系统状态 | `Charging` | `Not charging`，`IsCharging=0` |
| 输出使能 | `BATT_CHG_EN=1` | `BATT_CHG_EN=0` |
| CHGR 阶段 | 稳定时 `0x2606=0x83`，恒流 | `0x2606=0x87`，禁用 |
| CHGR 使能寄存器 | `0x2642=0x05` | `0x2642=0x00` |
| 输入挂起诊断字段 | `0` | `0` |
| ICL | USB sysfs 500 mA | 固件读回 1500 mA |
| FCC | AP 电池日志 600 mA | 固件读回 6500 mA |
| FV | AP 电池日志在本轮前后分别为 4490 mV 和 4530 mV，每电芯策略值 | `BATT_VOLT_MAX` 固件原始值 8,900,000 |
| USB 实际输入 | 约 4.88 V、491 mA | 约 4.9 V、500 mA |

ICL、FCC 和 FV 分列软件策略与固件读值。FCC 读回为非零只排除了“该属性读到零”，无法证明充电硬件正在使用该电流。原厂首次输出使能后仍短暂处于禁用阶段，且现有 HakiOS 固件限值与 Android SDP 投票不同，这些证据不足以支持单独写入 `BATT_CHG_EN=1`。完整接入须按目标设备条件复现输入、输出、FCC 和 FV 的策略，保留认证、温区、适配器分类、停止与退出路径。

本轮用本地只读诊断内核额外查询 `BATT_CHG_EN`、`USB_INPUT_CURR_LIMIT`、`BATT_CHG_CTRL_LIM` 和 `BATT_VOLT_MAX`，同时记录 OEM 缓冲区的 CHGR 原始值。复用 System03、Boot、Stage1、辅助卷、Wi-Fi 对象和 1021 字节展开命令行。23G90 内核完成 101 个单元及链接，Windows 和 WSL 载荷回读通过，PLQ110 真机 USB 双向各 64 KiB 通过，Wi-Fi 成功关联。宿主归档了 23 份 CRC 校验的控制台快照，其中保留 32 组完整的输入和充电器对照。诊断仅在本地载荷中，发布源码和充电控制保持原样。

## 原厂执行顺序

真机模块的 `oplus_chg_8350_hardware_init` 调用顺序与公开的非 SOCCP 路径一致。普通启动先走输入解除挂起，再以 500 mA 设置初始输入限流，然后解除充电输出挂起。上层 `oplus_wired_output_enable` 首次使能时运行这段初始化，并重新计算适用的 FV 投票和先前失败的 FCC 投票。后续输入、输出、FCC 和 FV 根据各自的投票更新。这里有两条独立的电流限制，ICL 是 USB 输入侧限流，FCC 是电池侧充电电流上限。[OnePlus 硬件初始化](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L9623-L9649) · [OnePlus 首次输出使能](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_mms_wired.c#L958-L999)

| 接口 | 原厂非 SOCCP 写入 |
| --- | --- |
| 输入挂起和限流 | USB SET `0x33`，`USB_INPUT_CURR_LIMIT`（`5`）。挂起写 0，解除写 `0xffffffff`，有线限流策略随后写以 µA 为单位的限制值。 |
| 充电输出使能 | 电池 SET `0x31`，`BATT_CHG_EN`（`0x18`）。停充写 0，解除挂起写 1。 |
| FCC | 电池 SET `0x31`，`BATT_CHG_CTRL_LIM`（`10`），单位 µA。原厂 MMS 在充电禁用时将传入的 FCC 变为 0。 |
| FV | 电池 SET `0x31`，`BATT_VOLT_MAX`（`8`），HAL 按适用的串联电芯和双向电荷泵配置处理。 |

协议写入来自原厂源码和真机模块。表中数值用于解释追踪，功能移植需保留完整的状态、保护和生命周期条件。[OnePlus 属性定义](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.h#L246-L337) · [输入和输出控制](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L7785-L7892) · [FCC 和 FV](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8450-L8512)

| Android 启动后 | 同一 SDP 链路的实机证据 |
| --- | --- |
| 5.144–5.433 s | 输出解除挂起成功，随后 `SPEC_VOTER` 应用 500 mA ICL。 |
| 5.439 s | `chg_en=1`、`suspend=0`，但 `0x2606=0x87` 的低三位仍为 7（禁用）。 |
| 5.714–5.723 s | `SPEC_VOTER` 投出 2200 mA FCC，温区投票再次解除输出挂起，并重跑 ICL 投票。 |
| 5.741 s | `0x2606=0x83` 的低三位变为 3（恒流）。 |
| 6.143 s 起 | SDP 策略将 FCC 调为 600 mA，本轮启动前 Android 的电池日志仍为 600 mA FCC、500 mA ICL 和 4490 mV 单电芯 FV 策略值。 |

使能读回与实际 CHGR 阶段在首次状态转换前有明确时间差。FCC 投票和再次解除输出挂起发生在两次寄存器采样之间，单凭时间顺序无法分离二者的贡献。CHGR 模式位按同平台参考寄存器定义解释。[Qualcomm CHGR 阶段和模式](https://android.googlesource.com/kernel/msm/+/7313d41a7d228987888a2600e85159118da39b09/drivers/power/supply/qcom/smb5-reg.h#37)

本轮返回 Android 后，原厂电量计重新绑定，同一 SDP 口再次报告 `Charging`。启动日志再次捕获先有输出使能但 CHGR 仍为禁用（5.047 s），随后 FCC 投票（5.587 s）和输出重新使能（5.594 s），紧接着 CHGR 进入恒流（5.613 s）。两次原厂启动均观察到这一顺序。
