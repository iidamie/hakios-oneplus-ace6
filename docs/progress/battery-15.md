# battery-15 · PLQ110 首次使用日期与充电状态一致性

## 电池详情

原厂 SN28Z729 HAL 在支持 Eco Design 时，通过 `OPLUS_DATA`（MAC `0x00b1`）读取首次使用日期和界面健康度。日期位于偏移 20，使用年、月、日打包字和独立校验字节。界面健康度位于偏移 23，使用百分比和独立校验字节。两项数据经同一次连续读取取得，分别校验。日期还检查日历范围及闰年。模式 5 在 GENI 上每 60 秒尝试读取一次，并在同批报告中保留已有的原始 SOH。首次使用日期与原厂界面健康度分别发布为 `BatteryData.Ace6FirstUseDate`、`BatteryData.Ace6OplusUISOH`。字段失效时从字典移除。制造日期和 Apple 自有健康度字段的来源及格式仍待确认。[原厂首次使用日期](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_sn28z729.c#L3506-L3550) · [原厂界面健康度](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_sn28z729.c#L3752-L3797) · [K90 的 BatteryData](https://github.com/iola1999/hackios-xnu-kernel/blob/bcc3590409f0d70a73af24b4cd960c46f1d1ea48/xnu/files/iokit/Kernel/AnnibaleBattery.cpp#L151-L183)

## 充电状态

USB 输入前后两次确认只能约束供电状态。充电策略可以在插头持续连接时变化，单次状态和单次输出使能可能来自切换两侧。模式 5 现在读取 `BATT_STATUS → BATT_CHG_EN → BATT_STATUS`，要求两次状态相同后再按 [battery-14 的策略](battery-14.md) 判定。若前后不一致，立即撤销先前的充电状态，独立保留供电信息，并等待下一轮完整采样。常规模式 3 沿用已验证的 USB 供电链路。原厂 Android 的策略输入与 Ace 6 的 PMIC 候选状态仍需实机对照。

## 验证

- Clang 和 GCC 的 ASan/UBSan 宿主回归通过，包含真实代码的 GENI 读请求、日期及健康度校验、ABI 兼容、IOKit 字典更新和缺失字段清理，以及 USB 持续接入时的充电状态切换、矛盾样本丢弃和下一轮恢复。
- PLQ110 iOS 23G90 内核编译并链接完全部 100 个编译单元，复用已核对的 Wi-Fi 对象。没有生成设备载荷或重建 System03。
- 本轮未上机。PLQ110 的 Eco Design 数据是否可读、模式 5 的固件读值，以及 iOS 设置页面的实际显示仍待验证。
