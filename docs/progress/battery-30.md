# battery-30 · PLQ110 有线充电控制传输

[battery-29](../analysis/battery-29.md) 确认同一电脑 SDP 口下，HakiOS 的充电输出保持禁用。原厂 Android 由有线充电驱动设置输入限流、输出使能、FCC 和 FV。本轮实现其中的 PMIC GLINK SET 传输层，现有内核运行入口继续只读。

## 原厂协议

| 控制 | SET opcode | 属性 | 原厂 PLQ110 写入口径 |
| --- | --- | --- | --- |
| USB 输入限流 | `0x33` | `5` | µA，`0` 表示挂起，`0xffffffff` 表示解除挂起 |
| 充电输出使能 | `0x31` | `0x18` | `0` 禁用，`1` 使能 |
| 电池充电电流上限 FCC | `0x31` | `10` | µA |
| 充电目标电压 FV | `0x31` | `8` | 每电芯 mV |

PLQ110 的原厂运行设备树在 `oplus,hal_sm8350` 节点声明 `oplus,batt_num=2` 和 `oplus,voocphy_bidirect_cp_support`。按原厂 HAL 的条件，FV SET 直接使用每电芯 mV，适用设备分支不做两倍换算。此前固件的 FV GET 读数为 8,900,000，其含义不能直接用于构造 SET。表内只定义协议口径，运行值由后续充电策略决定。[原厂 HAL SET 编码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L1071-L1087) · [原厂 FCC 与 FV 实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8450-L8514)

GET 和 SET 共用现有 PMIC GLINK 通道，同一时间只发送一笔请求。SET 应答检查报文长度、owner、类型、opcode、属性和固件返回码。有效 ACK 表示固件接受了请求，实际应用值仍需独立读回。2500 毫秒内未收到匹配回复时关闭通道，避免旧回复影响后续事务。超时保留写入结果未知，后续策略需重新读取状态后再决定动作。

## 验证和待完成项

- Clang 和 GCC 的 ASan/UBSan 宿主回归覆盖四种 SET 编码、错误的 opcode 或属性、截断应答、分片 ACK、固件拒绝、超时及通道隔离，并重跑 GET、USB 通知、双电芯读取、IOKit、SMC 和启动参数回归。
- PLQ110 23G90 内核完成 101 个单元编译与链接，沿用已核对 SHA-256 的 Wi-Fi 对象。本轮只构建内核，沿用现有 System03 及启动产物。
- 原厂 SDP 的 600 mA FCC 来自温区和有线规格表的投票。后续接入需核对电池在位与可信状态、有效温区、端口角色和 VBUS 条件、动态 FV/FCC 以及充满和停充条件，再处理部分写入失败及 ADSP 退出时的所有权交接。原厂启动投票的暂态值和单次 SDP 稳态值不作为通用驱动配置。
- 本轮未上机。现有遥测入口不调用 SET，未对设备执行充电配置写入。
