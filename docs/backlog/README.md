# 功能待办

- 扩大应用兼容性覆盖，记录 QQ、酷安和其他应用的具体页面与重现条件。
- 在现有真机基线之外补充 Metal 重载和长时间交互数据。
- 接入 AA605 面板硬件休眠与唤醒，验证 0x0A 电源状态、首帧、快速切换和返回加载器。
- 按不同 PLQ110 硬件和存储配置补充 UFS、无线网络与返回 Android 的复测记录。
- 补验 AA605 自动亮度在小幅照度变化、独立触控遮挡及手动亮度切换时的行为。原厂强光高亮的进入、退出和限幅仍待接入。[环境传感器验证范围](../progress/environment-14.md) · [亮度标定与强光高亮证据](../progress/environment-11.md)
- ADSP PAS 关停超时保持未解决，专项真机试验暂停。恢复时从 READY 至接管阶段的原厂状态对照切入。[ADSP 调查](../progress/adsp-pas-shutdown.md)
- PLQ110 已验证 GENI 采样、Darwin 容量字段、USB 拔插时 IOPS 的供电切换和返回 Android。模式 5 在 HakiOS 中观察到的充电状态与原厂 CDP 对照不一致，实际充电、暂停和充满仍待验收。电池首页已结束加载并显示原厂用量提示，历史用量曲线和 PowerLog Extended 交接待验。[充电真机验收](../progress/battery-16.md) · [用量页真机验收](../progress/battery-22.md)
- PLQ110 普通 SDP 拔插后已观察到 CHGR 恒流和 IOPS 充电。`battery-49` 冷启动时 Type-C 报 `FAULT`，需核对原始状态位。电池净充入及有效 FCC 待验证。ADC5 在本轮冷启动和重插后均取得两路有效温感，观察窗口内未再出现超时。历史首次超时阶段仍待确认。[ADC5 完成等待](../progress/battery-48.md) · [ADC5 与 SDP 真机结果](../progress/battery-49.md#plq110--23g90-真机结果)
- 电池健康详情持续加载，恢复专项暂缓。恢复时先补齐真实的性能管理状态来源，再对照原厂设置进程验证 `powerd` 的健康记录、首次解锁迁移和 IOPS 字段。[23G90 加载条件](../analysis/battery-21.md#电池健康) · [生产链与恢复条件](../progress/battery-26.md)

当前可用范围以[真机验证记录](../progress/ace6-status.md)为准。
