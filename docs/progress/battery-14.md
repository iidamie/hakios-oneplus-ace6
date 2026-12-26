# battery-14 · PLQ110 充电策略与电池详情

## 充电策略

原厂 Android 的系统充电状态由 `COMM_ITEM_BATT_STATUS` 提供，判断使用电池认证、供电、充满和充电禁用等策略。Ace 6 已有可读的 PMIC `BATT_STATUS`，它与 Android 策略状态的对应关系仍待实机确认。本轮保留 `ace6_battmgr=4` 的原始值记录，在显式 `ace6_battmgr=5` 下把满足一致性检查的候选状态交给 Darwin。常规电池遥测仍使用模式 3。[原厂充电策略](../analysis/battery-11.md) · [输出使能源码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

| 输入及证据 | 系统状态 |
| --- | --- |
| 同轮两次确认已接入，明确报告充电且充电输出已启用 | 充电 |
| 同轮两次确认已接入，明确报告暂停、充满或放电，且输出使能读数有效 | 未充电、充满或放电 |
| 确认 USB 已拔除 | 放电 |
| USB 已接入但状态未知、查询失败、输出使能与充电矛盾，或充电状态快照失效 | 充电状态未知，供电按独立快照发布 |
| USB 快照失效 | 供电和充电状态均未知 |

快照在插拔通知、PMIC 通道断开和超时时撤销已发布候选。同轮状态变化使用原有代次通知唤醒 SN28 线程。SOC 100%、电芯电流方向和输出使能分别保留原有含义。原厂写入路径以 0 禁用输出、以 1 启用输出，读取路径对值做布尔转换。本轮对候选判断只接受这两个合法值。

## 电池详情

SN28Z729 原厂 HAL 以 SMBus 读字获取 `0x2e` 的原始 SOH，范围 0–100。已有的原厂 Android I²C 记录两次返回 `5e 00`，即 94%。原始 SOH 与 Android 自己维护的界面 SOH 分别取值。Darwin 保留顶层容量和循环次数，并沿用 K90 的 `BatteryData` 字典提供循环次数、学习容量、设计容量和 `Ace6StateOfHealth`。读数缺失时省略 SOH 字段，双电芯来源撤下时删除其详情字典。学习及设计容量沿用此前 3191 mAh 和 3900 mAh 的串联电池口径。可采集的寿命统计和充电器设置尚待确认。[原厂 SN28Z729 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_sn28z729.c#L950-L977) · [K90 的 Darwin 字典](https://github.com/iola1999/hackios-xnu-kernel/blob/bcc3590409f0d70a73af24b4cd960c46f1d1ea48/xnu/files/iokit/Kernel/AnnibaleBattery.cpp#L151-L183)

## 验证

- Clang 和 GCC ASan/UBSan 宿主回归通过，覆盖 PMIC 编解码与通知、查询轮次和断链、USB 供电、GENI 与 GPIO 电量计、两个历史报告长度，以及 IOKit 属性写入与清理。新用例可在内核仓库执行 `python3 devices/ace6/test-battery-pmic-state.py` 和 `python3 devices/ace6/test-battery-publication.py`。
- PLQ110 的 iOS 23G90 内核完成 100 个编译单元和链接，沿用已核对摘要的 Wi-Fi 对象。System03 与设备载荷未重新打包。
- 本轮未做真机测试。PMIC 候选状态与 Android 策略的实机对照、powerd 和 IOPS 消费，以及 iOS 设置中电池详情页的显示仍待验收。
