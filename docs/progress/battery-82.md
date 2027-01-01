# battery-82 · UFCS 认证后的能力读取顺序

[battery-81](battery-81.md) 在 PLQ110 原装充电器上取得真实的 ADSP 认证通过判决，随后进入 `BATT_UFCS_WAIT_PDO` 并超时。该状态只有在收到 `0x74` 后才发 PDO 查询。

原厂 `oplus_ufcs_switch_check_work()` 在认证通过后依次查询线材 e-marker、厂商功率表和 PDO。同机原厂记录中的就绪通知依次为 `0x75`、`0x76`、`0x77`、`0x74`，`0x75` 至 `0x74` 相隔约 138.3 ms。原厂直到前两项能力查询结束才进入 PDO 就绪等待。Ace 6 此前在认证通过后立即开始 120 ms 的 PDO 等待，这个顺序差异在宿主复现了超时条件。原厂记录和 battery-81 来自两次独立会话，实际故障是否消失仍以 23G90 真机为准。[OnePlus UFCS 策略](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c#L3036-L3054) · [OnePlus ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L14146-L14181)

取得当前会话的认证通过判决后，按原厂顺序依次读取三项能力。各阶段仍使用独立的就绪通知和原有时限，提前到达的同会话通知可在对应阶段消费。等待或读回失败时结束探测，经过 SC8517 关断及 ADSP 退出确认后才交回普通充电。普通 5 V 探测和未进入 OnePlus 认证分支的适配器沿用各自的查询路径。

## 验证

- Clang 和 GCC ASan/UBSan 全部通过。UFCS worker 回归覆盖原厂通知节奏、提前通知、三个阶段各自缺少通知、读回超时和格式错误、附件与通道切换、认证拒绝及普通探测。既有 SDP、DCP、QC、温控、SN28、IOKit 和每种编译器 1,367 项 UFS 回归通过。
- 23G90 完整内核构建 105/105，Windows 和 WSL 的 XNUP 回读、Wi-Fi 遥测接收绑定通过。载荷复用 System03、Boot、Stage1、Wi-Fi 和辅助 APFS，沿用 1022/1023 字节的展开启动参数。

## 真机结果

- PLQ110 在 23G90 RAM 启动后换接原装充电器。原版 `ufcsd` 完成提交和退出，ADSP 再次给出当前会话的认证通过判决。随后读回 e-marker（20 V／12 A）、厂商功率表和两档 PDO（3.3–5 V／最高 6 A，5–11 V／最高 10.95 A）。PDO 就绪超时未复现。这些值为声明的能力上限。
- 下一阶段 `BATT_UFCS_SOURCE_HIGH` 拼出的 `SOURCE_INFO` 为零，按电压范围检查返回 `ERANGE`。驱动确认 SC8517 输出关断和 ADSP 退出后交回 5 V DCP，输入限流请求及读回均为 2 A。
- Wi-Fi 遥测留存 3,196 条连续记录。换接前与接回电脑后，USB 均通过双向各 65,536 字节校验。USB 退出日志确认手动五指返回，Android 启动及 SN28Z729 重新绑定通过。

## 源端遥测待办

同机模块的 `oplus_chg_adsp_ufcs_get_src_info()` 确认使用 USB GET `0x3e` 和 `0x3f`，与 Ace 6 一致。原厂能力查询完成后先发送初始 PDO 请求，再在充电监控和电流调节中读取 `SOURCE_INFO`。当前 5 V 探测在首次 PDO 请求前读取了该字段。这个时序差异需要独立验证。探测阶段的 PMIC 实测 VBUS 与开始充电后的适配器遥测应分别作为各自阶段的输入。高功率启动和动态限流尚未验收。[原厂 UFCS 启动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c#L3099-L3152) · [原厂保护采样](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c#L4946-L4971)
