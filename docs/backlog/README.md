# 功能待办

- 扩大应用兼容性覆盖，记录 QQ、酷安和其他应用的具体页面与重现条件。
- 在现有真机基线之外补充 Metal 重载和长时间交互数据。
- 接入 AA605 面板硬件休眠与唤醒，验证 0x0A 电源状态、首帧、快速切换和返回加载器。
- 按不同 PLQ110 硬件和存储配置补充 UFS、无线网络与返回 Android 的复测记录。
- 补验 AA605 自动亮度在小幅照度变化、独立触控遮挡及手动亮度切换时的行为。原厂强光高亮的进入、退出和限幅仍待接入。[环境传感器验证范围](../progress/environment-14.md) · [亮度标定与强光高亮证据](../progress/environment-11.md)
- ADSP PAS 关停超时保持未解决，专项真机试验暂停。恢复时从 READY 至接管阶段的原厂状态对照切入。[ADSP 调查](../progress/adsp-pas-shutdown.md)
- PLQ110 已验证 GENI 电量计持续采样、Darwin 容量字段和三轮 USB 拔插的供电类型切换。充电策略候选和电池详情属性已完成宿主回归。待对照原厂与 HakiOS 的实际充电、暂停及充满状态，并检查 powerd、IOPS 和设置详情页对循环次数、容量、首次使用日期与健康度的读取。物理插拔至界面更新的精确耗时也待验证。[插拔时序](../progress/battery-10.md) · [原厂充电状态](../analysis/battery-11.md) · [充电一致性与详情](../progress/battery-15.md)

当前可用范围以[真机验证记录](../progress/ace6-status.md)为准。
