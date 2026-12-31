# battery-69 · UFCS 运行时保护与 SC8517 关断

- 对照 PLQ110 安装模块，电池 worker 接入三路 BTB 温感的秒级检查、停机投票和当前附件的普通充电 1 A ICL 上限。宿主回归覆盖同一秒内重复转换、温感失效、停机阈值、AICL 限流和拔线清除。[原厂计数与投票](../analysis/battery-69.md#原厂保护的两个计数)
- 接入 worker 持有 SC8517 时的硬件关断，先读回 MOS 已停，再确认 watchdog 已禁用。宿主测试覆盖仍有 PMIC 应答在途、GLINK 换代、关断失败重试、worker 直接退出和已存在的第三方泵会话。[关断和交接](../analysis/battery-69.md#sc8517-停止和交接)
- Clang 与 GCC ASan／UBSan 完成 UFCS、SDP、DCP、QC、SN28、USB 热保护、电池发布及每套 1360 项 UFS 回归。完整 23G90 内核编译和链接通过，105／105 单元。
- 已再次核对 PLQ110 原厂 `ufcsd` 与本地取证副本摘要。23G90 暂无能运行原厂认证提供方的环境。模式 11 保持 5 V 探测，高功率启动和运行时动态 PDO 仍待接入与真机验证。[认证接入条件](../analysis/battery-69.md#23g90-认证接入条件)
- 载荷复用 System03、Boot、Stage1、Wi-Fi 和遥测辅助卷，仅替换内核。Windows、WSL 载荷回读和遥测接收端本地预检通过。扩展启动参数为 1022／1023 字节，保留五指返回。PLQ110 已用于并行的 Apple Services 验证，本轮 5 V 探测的 23G90 真机验收待进行。
