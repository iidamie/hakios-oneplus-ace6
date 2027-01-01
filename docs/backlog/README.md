# 功能待办

- 扩大应用兼容性覆盖，记录 QQ、酷安和其他应用的具体页面与重现条件。
- 在现有真机基线之外补充 Metal 重载和长时间交互数据。
- 接入 AA605 面板硬件休眠与唤醒，验证 0x0A 电源状态、首帧、快速切换和返回加载器。
- 按不同 PLQ110 硬件和存储配置补充 UFS、无线网络与返回 Android 的复测记录。
- 补验 AA605 自动亮度在小幅照度变化、独立触控遮挡及手动亮度切换时的行为。原厂强光高亮的进入、退出和限幅仍待接入。[环境传感器验证范围](../progress/environment-14.md) · [亮度标定与强光高亮证据](../progress/environment-11.md)
- ADSP PAS 关停超时保持未解决，专项真机试验暂停。恢复时从 READY 至接管阶段的原厂状态对照切入。[ADSP 调查](../progress/adsp-pas-shutdown.md)
- PLQ110 已验证 GENI 采样、Darwin 容量字段、USB 拔插时 IOPS 的供电切换和返回 Android。SDP 实际充电已通过后续验收并发布，CDP、暂停和充满的 UI 验收仍待完成。电池首页已结束加载并显示原厂用量提示，历史用量曲线和 PowerLog Extended 交接待验。[SDP 验收](../progress/battery-53.md) · [用量页真机验收](../progress/battery-22.md)
- PLQ110 普通 SDP 冷启动和拔插后已观察到 CHGR 恒流、IOPS 充电及 `0x2656` 的 600 mA FCC 配置。`battery-52` 复现后台温感采样延迟导致的成对读取拒收、样本过期与保护停机。`battery-53` 将采样移到普通内核执行组，在约 231 s 持续插线的保留快照中未再观察到该故障，并验证重插后使用新代次采样恢复充电。历史 `battery-50` 瞬态归因仍待确认。用户确认原厂 Android 的 SDP 使用中也会净放电，该条件按原厂一致行为记录。[采样失效分析](../analysis/battery-52.md) · [最新 SDP 真机结果](../progress/battery-53.md)
- `battery-50` 修正原始 WATER 候选位的无条件故障映射，并读取原厂固件湿度判定。真机取得 `0x63/0x29` 与干燥应答。修改涉及的 `0xa3/0xab` 状态有原厂历史记录及宿主回归，HakiOS 中尚未复现。`battery-49` 冷启动 `FAULT` 的历史原始字节缺失。ADC5 在冷启动和重插后均取得两路有效温感，历史首次超时阶段仍待确认。[Type-C 分析](../analysis/battery-50.md) · [ADC5 完成等待](../progress/battery-48.md)
- 电池健康详情持续加载，恢复专项暂缓。恢复时先补齐真实的性能管理状态来源，再对照原厂设置进程验证 `powerd` 的健康记录、首次解锁迁移和 IOPS 字段。[23G90 加载条件](../analysis/battery-21.md#电池健康) · [生产链与恢复条件](../progress/battery-26.md)
- USB DCP 已接入原厂 5 V／10 W 预算、AICL 阶梯、温度与电压档位。真机确认 2000 mA ICL、2200 mA 硬件 FCC 和净充电。物理过热关断与恢复及原厂 cooldown 等级映射待验。[DCP 真机验收](../progress/battery-56.md#plq110-真机结果) Wi-Fi 遥测已在 PLQ110、23G90 验证手机采集、充电器换线和电脑接收进程重启续传。启动高输出阶段源日志覆盖 18,162 字节，需改善采集吞吐。手机断网、采集进程重启、离线缓存导入及休眠连续性仍待真机验证。[遥测结果](../progress/battery-54.md)
- QC 2.0 和 QC 3.0 适配器已接入 5 V／9 V 开发配置，待核对实际 QC 分类、VBUS、限值读回、恒流、回落和拔插。QC 3.0 连续调压仍需确认原厂接口。[QC 2.0](../progress/battery-57.md) · [QC 3.0 适配器](../progress/battery-58.md)
- UFCS 模式 12 已在 23G90 验证按需 `ufcsd` 桥接、原装充电器 `0x71` 握手、当前附件的 ADSP 认证通过判决、e-marker／厂商功率表／PDO 读回和安全退出。首次 PDO 请求前的 `SOURCE_INFO` 返回零，需核实启动和运行时遥测的分界。高功率执行仍需接入外壳温度、完整曲线、运行时 PDO 调节，并确认 SC8517 持续运行时的物理 watchdog 行为。[USB 会话和握手](../progress/battery-80.md) · [认证应答](../progress/battery-81.md) · [能力读取](../progress/battery-82.md) · [关断](../analysis/battery-69.md) · [物理看门狗](../analysis/battery-67.md#物理看门狗)
- PLQ110 已通过 Windows 与原厂充电器之间的空闲链路换线验收。传输过程中拔线、其他主机与线缆组合待覆盖。[重枚举真机验收](../progress/usb-reenum-01.md#r3-真机验收)

当前可用范围以[真机验证记录](../progress/ace6-status.md)为准。
