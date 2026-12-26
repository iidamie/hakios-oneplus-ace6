# battery-16 · PLQ110 电池综合真机验收

在 PLQ110 的 iOS 23G90 上启动包含 [battery-15](battery-15.md) 的内核 `3a7a6946`，复用 System03、Boot、Stage1 和 Wi-Fi 产物。本地载荷启用模式 5 和只读观察程序，关闭定时返回。

| 验收项 | 结果 |
| --- | --- |
| SN28Z729 与 GENI | 连续取得至少 144 次有效样本。两路电芯各约 4 V，整包约 8 V，SOC 65–66%。学习满充 3191 mAh，设计容量 3900 mAh，循环 374 次。 |
| Darwin 与 IOPS | 用户拔下和插回电脑 USB，PMIC、IORegistry 和 IOPS 的外接电源状态均出现 `1 → 0 → 1`。IORegistry 与 IOPS 在同一观察样本内更新，物理插拔时间未独立记录。 |
| 充电策略 | 原厂在同一电脑 CDP 上报告 `Charging`。HakiOS 插回后确认外接电源，模式 5 发布 `Discharging`，IOPS 未报告正在充电。两次读数来自各自的运行会话，实际充电、暂停以及充满均未验收通过。 |
| 电池详情 | IORegistry 已发布原始 SOH 94% 和循环次数。原厂本次未提供首次使用日期及制造日期，其 UI SOH 为 0。HakiOS 保留缺失状态。 |
| 设置页面 | 电池百分比正常显示。用量卡片与电池健康页持续加载，健康详情未显示。 |
| USB、Wi-Fi 和返回 | USB 双向各 64 KiB 校验通过，Wi-Fi 成功关联。归档 214 份 CRC 校验的控制台快照。Android 完成启动，原厂 `sn28z729-battery` 重新绑定。最后一段快照未保留退出手势事件。 |

设置页的服务链路和后续修正见[电池健康与用量查询](battery-17.md)。
