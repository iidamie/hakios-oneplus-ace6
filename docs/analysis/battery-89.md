# battery-89 · PLQ110 UFCS 首次 PDO 的 PMIH010X 挂起读回

battery-88 在 ADSP 确认 USB ICL SET 0 后读到 `USB_SUSPEND_PMIC` 为 0，首次 PDO 因 `EBUSY` 中止。当轮没有直接读 PMIH010X 的实际控制位。[当轮真机结果](../progress/battery-88.md)

## 原厂写入和读回

PLQ110 原厂 Android 在 SPMI bus 0、SID 7 读得 `0x0104=0x51`、`0x0105=0x56`。同机 ADSP 固件在 `0x6011f4b0` 读取 PMIC subtype，`0x60040640` 对该型号写入 `0x2564` bit 0。原有属性 `USB_SUSPEND_PMIC`（GET `0x32/0x1d`）从 `0x2954` 读取，厂商 ADSP 日志也曾同时报告 `0x2564=0x01` 和 `suspend=0`。原有读回无法判定 SET ICL 0 是否已挂起这块 PMIC 的输入。[属性路径](battery-88.md#同机原厂路径)

同机原厂的充电轨迹先在 397.547101 s 发出 SET ICL 0，再在 397.718275 s 收到 `0x70`。随后 ADSP 分别应答 5000 mV 和 800 mA 请求。轨迹期间另有普通充电策略的 ICL 写入，因此仍需在 Ace 6 写入 PDO 时核对硬件挂起位。

## Ace 6 修改

模式 13 确认适配器、认证结果、温感与泵关断后，先读取湿度状态，再发送 SET ICL 0，随后等待同一附件和 GLINK 会话的功率就绪。`ace6_buck.c` 检查 PMIC 身份后经只读 SPMI observer 访问 `0x2564`。发出首次电压和电流请求前都确认挂起位。读取失败或挂起失效将取消事务并收完在途应答，退出确认完成后由 DCP 重新确认输入及限流。模式 12 继续只观察功率就绪。

## 宿主验证

Clang 和 GCC ASan／UBSan 全量回归通过，覆盖早到、迟到和缺失的功率就绪通知，挂起读失败，输入重新确认，以及在电压应答在途时失去挂起。即使在应答到达前重新挂起，已取消的事务也不会发出电流请求。23G90 内核完整构建 106／106。
