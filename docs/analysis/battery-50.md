# battery-50 · PLQ110 Type-C 原始状态与湿度判定

## 现场与已确认缺陷

`battery-49` 冷启动时两路连接器温感合格，但 Type-C 解码为 `FAULT`，SDP 策略停止输出。拔插后恢复 sink 并进入恒流。该轮没有保存冷启动的 `0x2b09/0x2b0b` 原始值，无法区分 WATER 与 VBUS_ERROR，也无法据此还原历史故障的具体位组合。[真机记录](../progress/battery-49.md)

旧 `ace6_battery_decode_typec()` 将 `0x2b0b` 的 WATER 候选位 `0x80` 和 VBUS_ERROR 位 `0x10` 同等处理，任一置位就返回 `FAULT`。既有同机原厂 Android 记录中，237 组寄存器快照均为 `0x2b09=0xa3`、`0x2b0b=0xab`，同时输出已使能、输入未挂起，CHGR `0x2606=0x83`，原厂电源接口报告 `Charging`。因此该映射会拒绝原厂实际允许的正常充电状态。

## 原厂契约

Qualcomm SMB5 的液体检测流程首先检查 CC 去抖。在已经完成去抖的连接上，`smblib_lpd_ra_open_work()` 退出原始 WATER 候选处理。进入候选流程后还要检测 SBU 电气状态，才产生最终的湿度结论。该源码提供候选位与最终判定的语义对照，PLQ110 的实际固件行为还由同机原厂快照和 GET 跟踪核对。[Qualcomm LPD 实现](https://android.googlesource.com/kernel/msm.git/+/b11404df6e6f68708aa4f113c3ad317d6ad65881/drivers/power/supply/qcom/smb5-lib.c#6699)

OnePlus HAL 的 `moisture_detection_status_show()` 通过 USB GET 读取 `USB_MOISTURE_DET_STS`。在已连接的原厂 Android 上跟踪 `battery_chg_write` 和 `battery_chg_callback`，确认请求为 owner `32778`、opcode `0x32`、property `9`，成功应答值为 `0`。同次读取的电池状态为 `Charging`，`usb_status=0`。查询只读取固件的湿度判定。[OnePlus HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L4830-L4850)

本地 ADSP 指令还显示 Type-C 更新流程按角色读取硬件状态，LPD 经过独立检测后更新结果。部分选取地址位于函数中部，现有伪代码未完整恢复该调用链。上述修改依据原厂完整寄存器快照、HAL 请求协议及 Qualcomm 去抖判断；固件的全部 PMIC 专有位语义仍未完整恢复。

## 修正范围

| 输入 | 处理 |
| --- | --- |
| VBUS_ERROR 置位 | 维持 `FAULT`，阻止启动充电。 |
| WATER 候选置位且 CC 未完成去抖 | 维持 `FAULT`。 |
| WATER 候选置位且 CC 已完成去抖 | 继续检查挂载状态和电气角色，并独立核对固件湿度判定。 |
| 固件湿度值为 `1`、缺失、被拒绝或非法 | 连接器保护不合格，停止或阻止启动充电。 |
| 固件湿度值为 `0` | 继续按温感、放电 GPIO、认证、电压和既有 SDP 投票判定。 |

原始 Type-C 字节与 CHGR 来自同一 OEM 应答，长度、地址和值域合格后才记录。每轮重启清空原始记录和湿度值，USB 事件或通道超时使旧轮次失效。状态变化日志保留原始字节与湿度判定，便于对应实际故障。

## 验证边界

Clang 与 GCC ASan／UBSan 通过原厂 `0xa3/0xab`、既有 `0x63/0x29`、WATER 未去抖、VBUS_ERROR、短报文、非法值、湿度拒绝及超时、USB 事件、停止与恢复等回归。实际 `battery_poll()` 路径验证湿度不合格会阻止启动，活动充电策略收到湿度 `1` 会停止。ADC5、放电 GPIO、GENI、SN28 和 IOKit 发布回归通过，23G90 内核编译并链接 104／104 单元。真机结果见阶段记录。[battery-50 验证](../progress/battery-50.md)
