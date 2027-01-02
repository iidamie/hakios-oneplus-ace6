# PLQ110 外壳温度输入

## 原厂采样链

PLQ110 原厂 Android 上，`horae` 的 `st-fitting` 线程在 21 秒内读取了四组温感并打开 `/proc/shell-temp`，相邻轮次约隔 5 秒。读取集合包含 SN28Z729 电池温度、六路 PM8550 温感和 PMIH010X 的 MOS BTB 温感。该集合对应观察到的拟合场景。各路输入对 `shell_back` 的权重、状态和场景切换条件还需要独立证据。[原厂外壳温度选择](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L6163-L6230)

同机 IIO 与 SPMI 跟踪将 18 次读取逐一关联到同次转换结果。六路均通过 PMK8550 SDAM0 即时槽向 SID 1 发起 Gen3 转换。配置使用比例校准、1360 抽取、一次平均及 200 µs 稳定，配置字节为 `01 80 01 18 80 <channel> 02`。这组现场数据从请求到结果读取耗时 1.284–1.363 ms。原厂 `qcom-spmi-adc5-gen3` 与 `qcom-vadc-common` 按 `0x4000` 满量程计算 100 kΩ 分压电阻，再用 `adcmap7_100k` 插值。表的单位为每摄氏度 1024，18 次处理结果均与原厂 IIO 一致。[Gen4 温感对照](battery-66.md)

| 原厂温区 | PM8550 通道 | 原始码 | 同次 IIO 处理值 |
| --- | --- | --- | ---: |
| `sys-therm-2` | Skin `0x144` | `0x1aef` | 32662 |
| `sys-therm-3` | Camera flash `0x145` | `0x1d33` | 29451 |
| `sys-therm-4` | WLAN `0x146` | `0x1ac5` | 32900 |
| `sys-therm-5` | PA1 `0x147` | `0x1b0e` | 32490 |
| `sys-therm-6` | Rear ToF `0x148` | `0x1b3e` | 32222 |
| `pm8550_gpio04_usr` | GPIO4 `0x14b` | `0x1a97` | 33164 |

设备树将 PM8550 GPIO 控制器放在 SID 1 的 `0x8800`，GPIO4 对应 `0x8b00`。原厂寄存器读回确认身份 `0x10/0x12`、正常输入模式、下拉 `4`、数字输入和 GPIO 外设使能均关闭。移植在使用这路 ADC 前仅检查该状态。ADC 通道独立选择模拟上拉。

## 共用 SDAM0

UFCS 开发配置复用 USB 温控线程。USB 接口确认和过热恢复优先，其次是到期的三路 BTB。健康的普通连接器采样间隙才读取六路 PM8550 温感，沿用约 5 秒的输入周期，最多使用当前 50 ms 连接器周期的剩余时间。六路完整且有效才发布快照。错误、超时、断开或超龄会使数据失效。后续 SDAM0 交易沿用既有的状态确认与排空流程。

物理温感独立于外壳温度拟合结果。原厂充电公共层在读取 `shell_back` 后还会根据电池温区、温差和 BMS 补偿选择给充电策略的温度。battery-92 已按该契约实现宿主模型。同机 `horae` 二进制含场景切换、缺省模型回退和拟合间隔调整的记录点。此前四组采样只覆盖当时选中的场景，拟合系数及运行时切换仍待确认。[温度选择宿主回归](../progress/battery-92.md) · [PDO 与看门狗](battery-67.md)
