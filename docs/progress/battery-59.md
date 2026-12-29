# battery-59 · PLQ110 UFCS 能力识别

- 以同机原厂模块、设备树及 Android 运行日志确认 ADSP 握手、设备信息、PDO 及退出读回。公开记录包含接口及验证边界。原始模块和日志在本地保存。[协议分析](../analysis/battery-59.md)
- `--battery-ufcs-probe` 选择开发配置 `ace6_battmgr=11`。复用既有 SDP/DCP、包认证与连接器保护。识别期间不提高输入电压或启用充电泵，固件退出确认后恢复正常有线策略。
- Clang 和 GCC 的 ASan/UBSan 宿主回归通过，覆盖 UFCS 消息、分片、早到通知、适配器实测数据读回、拔插和退出，以及既有 SDP/DCP/QC、SN28、USB 温感及每个编译器 1360 项 UFS 模拟用例。23G90 内核完整编译链接 104/104 单元。
- `battery-59-r2` 复用 System03、Boot、Stage1、已验证的 Wi-Fi 及遥测辅助卷。Windows 和 WSL 载荷读回通过，展开后的 cmdline 为 1022／1023 字节，支持五指返回。
- PLQ110 处于原厂 Android，电量为 100%，本轮尚未启动 23G90。待电量低于原厂 UFCS 入场门限后，用原装充电器和线材集中验收握手、PDO、源端读回、退出、换线后的 USB 双向传输和五指返回。高功率充电在保护和充电路径完成后单独验收。
