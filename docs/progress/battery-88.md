# battery-88 · UFCS 首次 PDO 前的输入挂起验收

模式 13 保留原厂 USB ICL SET 0，通过独立的 `USB_SUSPEND_PMIC` 读回确认普通充电输入挂起。输入或角色变化会使旧读回失效。[属性与驱动路径](../analysis/battery-88.md)

## 验证

- Clang 和 GCC ASan／UBSan 宿主回归通过。覆盖挂起应答的属性校验、读回为零、读取失败、输入重新确认和两条 PDO 写入。23G90 内核完整构建 105／105。
- PLQ110／23G90 确认原版 `ufcsd` 正常退出、当前会话认证、适配器能力和板级温感。探测 VBUS 为 4.975 V，ADSP MOS 为关断，进入等待后 190 ms 收到 `0x70` power-ready。
- USB ICL SET 0 收到 ADSP 成功应答。随后 `USB_SUSPEND_PMIC` 返回 0，状态机以 `EBUSY` 退出。两条 PDO SET 均未发送，首次 5 V／800 mA 和高功率充电仍待验收。
- ADSP 确认 UFCS 退出，SC8517 关断，DCP ICL 恢复 2 A。换线前后各完成双向 65,536 字节 USB 校验。Wi-Fi 遥测归档包含 2,826 条连续记录。USB 退出日志通过 CRC 校验并记录五指返回，随后 Android 启动完成，SN28Z729 重新绑定。
