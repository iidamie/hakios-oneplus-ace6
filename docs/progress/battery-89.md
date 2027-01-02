# battery-89 · UFCS 首次 5 V PDO 真机验收

PLQ110 的 23G90 开发载荷在原装充电器上完成首次 5 V／800 mA PDO 协商。该配置以充电泵关断为前提，协商读回后退出 UFCS，再恢复普通 DCP 充电。[输入挂起根因与修复](../analysis/battery-89.md)

## 充电链路

- 原版 ufcsd 完成本附件的材料提供并退出，ADSP 确认握手与会话认证。适配器能力和三路 BTB 采样通过，探测 VBUS 为 4.959 V。
- SET ICL 0 收到成功应答，183 ms 后观察到功率就绪。PMIH010X 0x2564 bit 0 为 1，5000 mV 和 800 mA 请求分别收到应答。
- SOURCE_INFO 报告 4.970 V／0 mA，独立 VBUS 读回 4.993 V，ADSP MOS 和 SC8517 均确认关闭。800 mA 是协商请求值，本轮未施加 UFCS 充电负载。SOURCE_INFO 温度字段未在本轮独立校准。
- ADSP 确认 UFCS 退出后，普通 DCP 的 ICL 请求和读回均为 2 A。USB 换线前后各通过双向 65,536 字节校验。
- Wi-Fi 遥测归档包含 2,766 条连续记录。USB 退出日志通过 CRC 校验并记录五指返回。Android 启动完成，SN28Z729 重新绑定。Android 侧的保留控制台在重启后不可用。

## 宿主与构建

Clang 和 GCC ASan／UBSan 全量回归通过，内核完整构建 106／106。RAM 载荷复用已核对摘要的 System03、Boot、Stage1、Wi-Fi 和辅助卷，仅替换内核。展开的 cmdline 为 1022 字节，保留模式 13、运行时 USB 和五指返回。
