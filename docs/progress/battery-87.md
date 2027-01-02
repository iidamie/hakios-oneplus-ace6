# battery-87 · UFCS 首次 PDO 请求

PLQ110 原厂在首对 5000 mV／800 mA 请求前通过 `WIRED_CHARGE_SUSPEND` 挂起普通充电输入。安装驱动的非 SOCCP 路径通过 USB SET ICL 写入 0，首次 PDO 的电压、电流使用两个单独的 SET。适配器 `SOURCE_INFO` 是随后查询的测量值，独立的有线 VBUS 来自 PMIC `VOLTAGE_NOW`。[原厂启动和同机取证](../analysis/battery-67.md) · [PDO 事务](../analysis/battery-68.md) · [原厂输入挂起](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L7785-L7808)

模式 13（`--battery-ufcs-initial-pdo`）复用模式 12 的原版 `ufcsd` 和能力探测。通过当前附件及 GLINK 通道的 ADSP 认证后，还需观察 `0x70`，核对线材、厂商功率表和 PDO、确认 USB 未受潮、SC8517 空闲并独立读回 ICL 为零。GLINK 单槽先匹配电压成功应答，再匹配电流成功应答。读回适配器测量和实际有线 VBUS 后，核对 ADSP MOS 和物理 SC8517 空闲状态。

保护撤销、拔插、退出和通道更换都会取消未完成的请求。原通道上的在途应答由 PDO 执行器排空。只有在既有退出核对通过后，普通充电策略才重新进行准入和启动。模式 12 仍用于 5 V 能力探测，模式 13 是显式开发配置。

## 验证

- 宿主夹具覆盖认证拒绝、线材限流、受潮、ICL 独立读回、两条应答、温感撤销、拔线、角色与通道切换、退出和普通充电重新准入。检查适配器测量缺失、超出请求电流、独立 VBUS 异常及 MOS 状态异常。
- Clang 和 GCC ASan／UBSan 回归通过，每种编译器均通过 1374 项 UFS 用例。23G90 内核完整构建 105／105。
- PLQ110／23G90 使用原装充电器验证了原版 `ufcsd` 正常退出、当前会话认证、线材及两档 PDO 读回、三路 BTB 与六路板级温感。探测 VBUS 为 4.988 V，ADSP MOS 为关断。进入就绪等待后 191 ms 收到 `0x70`。
- USB ICL SET 0 收到成功应答，随后独立 GET 返回非零，`BATT_UFCS_PDO_CHECK_ICL` 以 `EBUSY` 中止。日志未记录具体 ICL 值，也未确认实际硬件挂起位。两条 PDO SET 和后续源端读回待验。
- 退出后确认 ADSP 结束 UFCS、SC8517 关断，DCP ICL 恢复 2 A。换线前后 USB 各通过双向 65,536 字节校验，Wi-Fi 遥测收到 3,446 条连续记录。五指返回后 Android 启动完成，SN28Z729 重新绑定。
