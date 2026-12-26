# battery-11 · PLQ110 原厂充电状态来源

## Android 系统状态

原厂 `oplus_comm_check_battery_status()` 综合电池在位、认证、外部供电、充满条件、温区以及停充和挂起投票，计算 `COMM_ITEM_BATT_STATUS`。停充判断和放电判断分别检查充电禁用投票和充电挂起投票。有线已连接时，策略仍可报告 `Not charging` 或 `Discharging`。充满判断另有温区、电压、电流、持续时间和显示电量条件。`charge_type` 也由此策略层生成，包含按电芯电压判定的充电阶段。普通 SDP 供电期间仍可能读到 `Fast`。[原厂充电策略](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L2780-L2993) · [系统电源属性](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_gki.c#L709-L801)

PLQ110 在原厂 Android 中通过电脑 USB SDP 连续采集 15 组只读样本，首尾相隔约 32 秒。每组按顺序读取电池和 USB 的 sysfs 属性，物理插头在采集期间保持连接。结果如下。

| 项目 | 观测 |
| --- | --- |
| 系统电池状态、充电类型、SOC | 全程为 `Charging`、`Fast`、64% |
| 电量计电流 | −124 至 +1041 mA |
| USB 端状态、电压、电流 | 持续在线，4.872 至 4.906 V，487 至 497 mA |
| `mmi_charging_enable` | 全程为 1，原厂只读回调检查对应的 MMI 停充投票 |

电量计电流跨过零点时，系统充电状态未变化。电流样本能够用于电量计遥测，无法单独复现原厂状态。样本只覆盖普通 USB 连接下的 `Charging`，暂停、充满和断开对照仍待采集。[原厂 MMI 属性实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_configfs.c#L1385-L1398)

## 固件与电量计接口

沿用 [battery-02](battery-02.md) 从 PLQ110 提取的原厂模块，核对非 SOCCP 分支和公开源码。

| 接口 | 核对结果 |
| --- | --- |
| `BATT_STATUS` | PMIC GLINK GET opcode `0x30`、property `0x00`。[battery-01](../progress/battery-01.md) 的回复在插拔期间始终为 `2`，同批 SOC、温度和电流也固定。该路径缺少随实际状态变化的实机证据。 |
| `BATT_CHG_EN` | `oplus_chg_8350_output_is_suspend()` 使用 GET opcode `0x30`、property `0x18`。原厂在充电输出使能和挂起路径使用该属性。能否反映实际流入电芯的电流以及充满状态，仍待实测。 |
| `BATT_GET_CHG_PATH_STATUS` | `oplus_chg_get_chg_path_status()` 使用 GET opcode `0x30`、property `0x3b`。原厂把回复用于 12 V 供电路径诊断。真机的 sysfs `chg_path` 只有写回调，用于选择充电路径。本轮未访问该写接口。 |
| `bms_status` | 模块中的读回调打印驱动缓存字段，真机电池属性目录无此节点。 |
| SN28Z729 `GAUGEING_STATUS` | 原厂对 MAC `0x0056` 执行诊断读取。当前公开实现未能确认可用于发布系统充电状态的位定义。 |

[原厂 HAL 与协议](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c) · [有线供电路径诊断](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L914-L941) · [原厂充电路径属性](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_configfs.c#L2672-L2712)

## 发布与验收边界

继续使用 [battery-10](../progress/battery-10.md) 已验收的 `USB_IN_STATUS` 发布外部供电切换。当前双电芯模式的 `Ace6ChargingStateKnown` 保持 false。恢复充电状态接入前，需在原厂和 HakiOS 对照有效输入下的充电、暂停、充满，以及移除输入后的状态。候选读数须能随状态转换，遇到超时、断链或样本失效时按未知处理。

本轮仅完成 Android 真机只读采样和源码审计。内核及载荷沿用 battery-10 基线，未启动 HakiOS 进行新一轮验收。原始样本、原厂模块反汇编和本机固件版本记录保存在本地。
