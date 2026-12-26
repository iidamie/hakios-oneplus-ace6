# battery-10 · PLQ110 原厂 USB 输入检测与状态发布

## 原厂依据

PLQ110 的 Android `oplus_plugin_irq_work` 和 `oplus_chg_8350_input_present` 通过 `USB_IN_STATUS` 检测输入。原厂设备树采用非 SOCCP 路径。公开源码的枚举和从实机读取的 `oplus_chg_v2.ko` 都确认该路径使用 GET opcode `0x32`、property `0x32`。`0x2d` 属于模块中的 SOCCP 分支。Android 有线电源层再据此维护 `WIRED_ITEM_PRESENT` 和 `WIRED_ITEM_ONLINE`。[OnePlus 原厂 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c) · [有线状态机](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/mms/oplus_mms_wired.c)

## 状态切换

[battery-09](battery-09.md) 实测从 PMIC 在线确认到内核发布为 11 毫秒，首条保留的通知到用户态观测为 1.611 秒。宿主复现进一步确认，事件可以提前发出查询，但成功发出后，旧的轮询截止时间仍可能延后处理回复。本轮在开始新查询时清除旧截止时间。

SN28 模式接收原厂 USB 通知，读取 `USB_IN_STATUS` 后立即发布输入存在状态，并在随后完成电压、电流和适配器类型采样。采样前后两次输入状态一致时才发布同批的适配器信息。期间有新通知时，先取走正在等待的回复，再开始新采样，避免发布上一连接的适配器信息。周期读取仍用于无通知时确认状态。实际充电状态仍为未知。

## 验证

Clang 和 GCC ASan/UBSan 通过 PMIC codec、GLINK、SN28、GENI 和电源属性回归。另以模拟时钟和 PMIC 单独执行生产查询状态机，覆盖周期截止时间前通知、先发布输入状态、附属读数未到、在途查询被插拔打断和通道关闭。23G90 内核完整编译并链接，RAM 载荷沿用 System03、Wi-Fi、Boot、Stage1 和启动参数。

PLQ110 / 23G90 真机启动后，运行态 USB 双向各通过 65,536 字节校验，Wi-Fi 完成硬件关联，SN28 持续读取两路电芯电压、整包电压、SOC 和 3191 mAh 学习满充容量。只读观测程序在重新连接后回传了三轮完整的拔线和插回记录。用户反馈本轮界面上的电源状态反应很快。

| 实机动作 | 首次观测到 IORegistry 和 IOPS 都已切换 |
| --- | ---: |
| 第一次拔线，切到电池供电 | 开机后 59.378 秒 |
| 第一次插回，切到外部供电 | 开机后 64.688 秒 |
| 第二次拔线，切到电池供电 | 开机后 84.921 秒 |
| 第二次插回，切到外部供电 | 开机后 89.453 秒 |
| 第三次拔线，切到电池供电 | 开机后 321.796 秒 |
| 第三次插回，切到外部供电 | 开机后 326.708 秒 |

这六次切换中，两项接口都在同一笔观测中反映新状态。表内为设备运行时钟上的观测时刻。物理插拔时刻未打点，无法计算端到端时延。`Ace6ChargingStateKnown` 全程为 false。

Android 启动完成后，确认原厂 `sn28z729-battery` 驱动重新绑定。共保存 97 份通过 CRC 校验的运行态控制台快照，返回过程的最终内核日志未取得。
