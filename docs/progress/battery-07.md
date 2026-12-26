# battery-07 · PLQ110 双电芯容量和循环次数

## 原厂 Android 对照

在 PLQ110 上，按适配器 5 和地址 0x55 过滤原厂驱动的 I²C 读写事件。配对的寄存器地址和返回字节来自 Android 自己发出的事务。

| 寄存器 | 原厂总线采样 | 含义 |
| --- | --- | --- |
| `0x10` | `aa 08` | 剩余容量 2218 mAh |
| `0x12` | `77 0c` | 实测满充容量 3191 mAh |
| `0x2a` | `76 01` | 374 次循环 |
| `0x2c` | `46 00` | 电量计 SOC 70% |

同一采样窗口，Android 界面电量为 70%，USB 在线且原厂报告 `Charging`。原厂 `charge_counter` 为 4436 mAh，等于寄存器剩余容量乘二。设备树和 `charge_full_design` 均给出单电芯电压口径的等效设计容量 7800 mAh。原厂 `battery_fcc` 为 6946 mAh。实机模块的 `battery_fcc_show` 在 `0x481f8–0x48240` 读取缓存的容量，按条件加入百分比修正项，并在设计容量处限幅。该 sysfs 字段与电量计直读值的口径不同。[SN28Z729 寄存器](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/gauge_ic/oplus_hal_sn28z729.h) · [MMS 电量计聚合](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/mms/oplus_mms_gauge.c)

## 驱动与验证

现有 GENI 和显式 GPIO 对照后端共用容量及循环计数的 SMBus 字读取。三项数据和电压、SOC、温度、电流一起校验，完整样本通过后才发布给 Darwin。整包电压约为单电芯电压两倍，使用与该电压配套的串联电荷量，设计容量为 3900 mAh。保留电量计原始 SOC 作为百分比来源。剩余容量和循环计数为零时按有效读数处理。

原厂通过 Oplus common 充电策略生成系统充电状态。现有 PMIC GLINK 的电池 GET 在先前验收中读到默认值，其 USB GET 可提供在线状态。原厂 `BATT_ADSP_GAUGE_INIT` 是 SET，原厂源码没有证明该操作会提供同一口径的充电状态。当前真机载荷继续把充电状态标为未知。[PMIC GLINK 验收](battery-01.md) · [原厂充电状态](../analysis/battery-02.md)

Clang 和 GCC 的 ASan/UBSan 回归通过 SN28 寄存器读取和范围校验、零值、GENI 及 GPIO 生命周期、BSD 电源属性和 PMIC GLINK。23G90 内核编译和链接通过 100 个单元。

RAM 载荷复用 battery-06 的 System03、Boot、Stage1、辅助卷和 Wi-Fi 工件，沿用手动五指返回。PLQ110 / 23G90 通过 USB 双向各 65,536 字节校验和 Wi-Fi 关联。GENI 在第 24 组采到两电芯 4058 / 4060 mV、整包 8119 mV、SOC 70%、剩余容量 2213 mAh、满充容量 3191 mAh、374 次循环，USB 在线。满充容量和循环次数与原厂总线取证一致，剩余容量随运行负载变化。

49 份 CRC 校验通过的控制台快照中无电量计采样失败。五指返回时电量计线程退出，记录为 `live=0 safe=1`。Android 随后完成启动，`sn28z729-battery` 重新绑定到 `5-0055`。系统电源详情页、充电状态与热插拔仍需单独验收。
