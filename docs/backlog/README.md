# 功能待办

- 扩大应用兼容性覆盖，记录 QQ、酷安和其他应用的具体页面与重现条件。
- 在现有真机基线之外补充 Metal 重载和长时间交互数据。
- 接入 AA605 面板硬件休眠与唤醒，验证 0x0A 电源状态、首帧、快速切换和返回加载器。
- 按不同 PLQ110 硬件和存储配置补充 UFS、无线网络与返回 Android 的复测记录。
- 补验 AA605 自动亮度在小幅照度变化、独立触控遮挡及手动亮度切换时的行为。原厂强光高亮的进入、退出和限幅仍待接入。[环境传感器验证范围](../progress/environment-14.md) · [亮度标定与强光高亮证据](../progress/environment-11.md)
- ADSP PAS 关停超时保持未解决，专项真机试验暂停。恢复时从 READY 至接管阶段的原厂状态对照切入。[ADSP 调查](../progress/adsp-pas-shutdown.md)
- PLQ110 已验证 GENI 采样、Darwin 容量字段、USB 拔插时 IOPS 的供电切换和返回 Android。模式 5 在 HakiOS 中观察到的充电状态与原厂 CDP 对照不一致，实际充电、暂停和充满仍待验收。电池健康仍需核对 IOPS 健康字段和性能管理状态。用量卡片的 PowerLog 启动冲突已修正打包配置，原厂服务应答和页面加载仍待真机验收。[真机验收](../progress/battery-16.md) · [23G90 加载条件](../analysis/battery-21.md) · [PowerLog 启动修复](../progress/battery-22.md)

当前可用范围以[真机验证记录](../progress/ace6-status.md)为准。
