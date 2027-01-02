# battery-85 · UFCS 首次 PDO 功率就绪

原厂 ADSP HAL 在 PDO SET 前最多等待 37 个 20 ms 周期。固件的 `0x70` 表示可接受 PDO 设置，`0x74` 表示 PDO 列表可读。此前 5 V 探测在能力、VBUS 和 MOS 读回完成时立即退出。该时点上的 `power_ready=0` 只描述当时的状态。在同机原厂记录中，`0x70` 比 `0x74` 晚约 192.8 ms。[原厂 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L14054-L14099) · [原厂记录与此前探测](battery-83.md)

PMIC 传输层保留当前会话的 `0x70` 状态。批量取出其他通知时保留该状态，确认附件变化、固件复位、通道替换或提交新的 START 时清除，提交 EXIT 或候选事务收到两条 SET 应答后也会清除。模式 12 在已验证的原装适配器上，完成能力、5 V VBUS 和 MOS 读回后观察最长 740 ms 的就绪窗口。观测期间继续检查附件、通道、输入角色及保护。记录结果后经原有退出核对交回普通充电。

## 验证

- Clang 和 GCC ASan/UBSan 回归覆盖早到、晚到、超时、重复通知、角色刷新、确认拔插和通道替换。宿主 PDO 执行器在取走其他通知后仍能读到 `0x70`，双 SET 应答后清除状态。既有 UFCS、SN28、温控、SDP／DCP／QC、IOKit 和每编译器 1367 项 UFS 回归通过。
- 23G90 内核完整构建 105/105。Windows 和 WSL 载荷回读与 Wi-Fi 接收器绑定通过。仅替换内核，复用 System03、Boot、Stage1、Wi-Fi 和辅助 APFS，展开启动参数为 1022/1023 字节。
- 模式 12 仍为 5 V 探测。高功率验收需要外壳温度提供方、完整充电曲线、运行时 PDO 保护和 SC8517 持续 watchdog 证据。[待办](../backlog/README.md)

## 第一次真机结果

PLQ110 启动 23G90，换线前 USB 双向各 65,536 字节校验通过。Wi-Fi 遥测和原厂服务等待标记可读。换接充电器后，PMIC 报告 DCP，UFCS 的 `CHECK_MOS` 阶段返回 `EPERM`，普通 5 V DCP 恢复并读回 2 A 输入限流。此次探测未进入握手或 `0x70` 等待，六路板级温感也未能在 UFCS 能力日志中验收。

Wi-Fi 留存 3,951 条连续记录。接回电脑后重新枚举，USB 双向各 65,536 字节校验通过。USB 退出日志记录五指手势，原厂 Android 完成启动，SN28Z729 重新绑定。

## r2 · 换线后的 BTB 准入

确认拔插会清空温感快照。ADC 线程先发布两路连接器样本，再执行三路 BTB 转换。宿主回归复现了两路已有效、三路仍缺样时，预检把缺样当作拒绝并结束本次探测的竞态。首次真机日志只保留了 `EPERM`，没有记录三路 BTB 当时各自的状态。

r2 将 BTB 采样状态纳入准入流程。确认充电泵空闲后，最多等待一个 500 ms 监控周期获取缺失样本，过热、超时和附件作废均拒绝进入原厂服务。读取快照后判定新鲜度。Clang 和 GCC ASan/UBSan 回归覆盖迟到样本、超时、过热和换附件。23G90 内核完整构建 105/105，载荷回读和遥测接收器绑定通过。

PLQ110／23G90 的换线重测中，原装充电器识别为 DCP（type 2、subtype 0），两路连接器温感约 24 °C。UFCS 进入 `WAIT_BTB`，随后返回 `ETIMEDOUT`，握手和 `0x70` 的验收仍未完成。普通 DCP AICL 恢复，输入限流读回 2 A。Wi-Fi 记录 3,209 条连续序号，换接前和接回电脑后 USB 双向各 65,536 字节校验通过。USB 退出日志记录五指手势，原厂 Android 和 SN28Z729 恢复。对 BTB 采样生产路径的后续修复见 [battery-86](battery-86.md)。
