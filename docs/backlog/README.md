# 功能待办

- 扩大应用兼容性覆盖，记录 QQ、酷安和其他应用的具体页面与重现条件。
- 在现有真机基线之外补充 Metal 重载和长时间交互数据。
- 接入 AA605 面板硬件休眠与唤醒，验证 0x0A 电源状态、首帧、快速切换和返回加载器。
- 按不同 PLQ110 硬件和存储配置补充 UFS、无线网络与返回 Android 的复测记录。
- 补验 AA605 自动亮度在小幅照度变化、独立触控遮挡及手动亮度切换时的行为。原厂强光高亮的进入、退出和限幅仍待接入。[环境传感器验证范围](../progress/environment-14.md) · [亮度标定与强光高亮证据](../progress/environment-11.md)
- ADSP PAS 关停超时保持未解决，专项真机试验暂停。恢复时从 READY 至接管阶段的原厂状态对照切入。[ADSP 调查](../progress/adsp-pas-shutdown.md)
- PLQ110 已验证 GENI 采样、Darwin 容量字段、USB 拔插时 IOPS 的供电切换和返回 Android。模式 5 在 HakiOS 中观察到的充电状态与原厂 CDP 对照不一致，实际充电、暂停和充满仍待验收。电池首页已结束加载并显示原厂用量提示，历史用量曲线和 PowerLog Extended 交接待验。[充电真机验收](../progress/battery-16.md) · [用量页真机验收](../progress/battery-22.md)
- 已真机核对 SDP 输入遥测、USB 供电切换、两路 Qmax 和整包 Qmax。同一 SDP 口下 HakiOS 实测充电输出禁用，原厂通过有线初始化和投票进入恒流。SDP 受电与充电限制读回已完成宿主回归。待接入电池认证、原厂降额记录、有效充电投票和充电执行，集中验证实际充电、保护停充、拔插及系统返回。[USB 输入与 Qmax 真机验收](../progress/battery-27.md) · [原厂有线充电启动链](../analysis/battery-29.md) · [SDP 受电与限制读回](../progress/battery-36.md)
- 电池健康详情持续加载，恢复专项暂缓。恢复时先补齐真实的性能管理状态来源，再对照原厂设置进程验证 `powerd` 的健康记录、首次解锁迁移和 IOPS 字段。[23G90 加载条件](../analysis/battery-21.md#电池健康) · [生产链与恢复条件](../progress/battery-26.md)

当前可用范围以[真机验证记录](../progress/ace6-status.md)为准。
