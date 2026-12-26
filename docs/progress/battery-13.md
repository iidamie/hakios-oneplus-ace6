# battery-13 · PLQ110 Darwin 供电与充电状态发布

原厂 Android 将有线输入和系统充电状态分开。系统状态使用充电策略层的结果，可能在外部供电期间报告充电、放电、未充电或充满。K90 也分别发布外部供电、`IsCharging` 和 `FullyCharged`，状态来源是其充电器链路。Ace 6 复用这层发布语义，已接入 USB 时继续等待经过验证的 Ace 6 状态来源。[原厂策略和实机对照](../analysis/battery-11.md) · [K90 电池属性发布](https://github.com/iola1999/hackios-xnu-kernel/blob/bcc3590409f0d70a73af24b4cd960c46f1d1ea48/xnu/files/iokit/Kernel/AnnibaleBattery.cpp#L193-L213)

内核先校验充电状态与电池在位、外部供电是否一致，再从同一状态更新充电 sysctl、剩余充电时间和 IOKit 属性。电池缺失、输入未知、枚举越界，以及断开供电时收到充电或充满状态，都会按未知发布。IOKit 使用明确的充满状态设置 `FullyCharged`，避免电量显示 100% 时同时报告充电和充满。供电连接属性独立更新。

双电芯报告增加 `Ace6ChargingState`，保留 `Ace6ChargingStateKnown` 和 `Ace6USBStateKnown`。状态值沿用 Linux 电源接口的 0 未知、1 充电、2 放电、3 未充电、4 充满。SN28 在 USB 确认断开时发布放电，USB 已接入或输入快照失效时发布未知。PMIC 原始充电状态仍通过 [battery-12](battery-12.md) 的显式诊断配置记录。

在 Clang 和 GCC 的 ASan/UBSan 下，电池内核回归、PMIC 和 GENI 回归均通过。宿主 IOKit 模型执行实际属性写入函数，覆盖充电、暂停、充满、拔插、状态失效、100% 时仍在充电，以及双电芯数据退出后的属性清理。每次报告均检查属性写入后更新通知。23G90 内核完成全部 100 个编译单元和链接。本轮未上机，powerd 和 IOPS 的实际消费行为仍待真机验证。
