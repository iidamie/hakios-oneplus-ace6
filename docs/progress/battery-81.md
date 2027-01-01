# battery-81 · UFCS 认证应答长度

[battery-80](battery-80.md) 已恢复 PLQ110 原装充电器的 UFCS 握手。随后 ADSP 返回独立认证应答，帧匹配当前请求，声明数据长度为 1 字节。Ace 6 解码器把承载结果的 64 位字段宽度当成最小有效长度，提前返回 `EPROTO`。

同机 Android 安装模块的 `battery_chg_callback` 在 `0x1fbd64–0x1fbd9c` 对声明长度检查 1–128 字节。消息 ID 3 在 `0x1fc0e4–0x1fc0f0` 将第一个结果字段转为布尔值。Ace 6 现在按声明长度读取该字段内的数据，仍检查完整帧、消息 ID、目标请求、附件和 GLINK 通道代次。零值表示拒绝，声明范围外的填充字节无法改变判决。供应确认与 `0x75` 通知继续只推进各自的状态。[OnePlus ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L955-L1004)

Clang 和 GCC ASan/UBSan 均通过。协议和 GLINK 回归覆盖 1 字节通过与拒绝、带非零填充的拒绝、8 字节结果、空结果、超长结果、错误消息、分片应答及附件和通道变化。既有充电、温控、SN28、IOKit 和 UFS 回归通过，23G90 完整内核构建 105/105。

本轮只更换内核。Windows 和 WSL 的 XNUP 回读及 Wi-Fi 遥测接收绑定通过。载荷复用 System03、Boot、Stage1、Wi-Fi 和辅助 APFS，展开启动参数为 1022/1023 字节。

## 真机结果

- PLQ110 在 23G90 RAM 启动后换接原装充电器。原版 `ufcsd` 提交数据并正常退出，ADSP 确认供应，随后收到 `0x71` 握手和当前附件的独立认证通过判决 `ACE6_UFCS_VERIFIED`。
- 认证后进入 `BATT_UFCS_WAIT_PDO` 并超时。SC8517 输出关断和 ADSP 退出读回通过，5 V DCP 接管后的输入限流请求与读回均为 2 A。能力读取顺序的修复见 [battery-82](battery-82.md)。
- Wi-Fi 留存 3,384 条连续记录。换接前和接回电脑后，USB 各通过双向 65,536 字节校验。Android 已完成启动，SN28Z729 已重新绑定，本次未捕获五指返回标记。
