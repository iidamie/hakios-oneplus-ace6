# battery-28 · PLQ110 充电控制器状态发布

原厂 Android 的 `Charging` 由 AP 侧 `COMM_ITEM_BATT_STATUS` 发布，其输入包括供电、停充和挂起投票、充满策略等。Ace 6 模式 5 此前把 PMIC `BATT_STATUS` 同值回复当作系统状态。在 [battery-01](battery-01.md) 的 USB 拔插期间该值一直是 `2`，在 [battery-27](battery-27.md) 的 SDP 复现中同样发布为 `Discharging`。读取两次可以约束采样一致性，但无法建立与原厂策略的对应关系。[原厂状态判定](../analysis/battery-11.md)

本轮 PLQ110 原厂只读对照在相同电脑 SDP 口报告 `Charging`、USB 输入约 491–497 mA、输入限流 500 mA、SOC 90% 和 `batt_full=0`。原厂 HAL 同时记录 `chg_en=1`、`suspend=0`、`0x2606=0x83` 与 `0x260b=0xb2`。真机模块对应的 `oem_read_buffer` 发送 16 字节、opcode `0x10000`，请求 512 字节数据区。原厂诊断代码从该区读取上述地址和值。按 Qualcomm CHGR 位定义，日志中的状态是恒流阶段且有充电模式启用。[OnePlus HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L7549-L7595) · [Qualcomm CHGR 定义](https://android.googlesource.com/kernel/msm/+/7313d41a7d228987888a2600e85159118da39b09/drivers/power/supply/qcom/smb5-reg.h#37)

模式 5 改用同一份只读 CHGR 快照，综合硬件阶段和启用位判定是否充电。暂停、禁用和抑制映射为 `Not charging`，硬件终止还需与 100% SOC 同时成立才发布 `Full`。USB 输入仍以 `USB_IN_STATUS` 独立确认。报文错误、超时和中途拔插会撤销充电状态，缺失时报告未知。恒流阶段与电芯净电流分开发布，即使设备负载高于输入也不会把净电流用作策略状态。K90 同样以 CHGR 阶段为首要信号，Ace 6 使用 OnePlus 固件的只读接口获取阶段。[K90 CHGR 映射](https://github.com/iola1999/hackios-xnu-kernel/blob/e39199a5dfb9c5777d8d75b21d2375db83d5c065/xnu/files/bsd/dev/annibale/annibale_battery.c#L893-L922)

Clang 和 GCC 的 ASan/UBSan 宿主回归通过，覆盖所有 CHGR 阶段、模式停用、错误地址及长度、528 字节 GLINK 分片与环形队列回卷、拔插、超时恢复及 IOKit 发布。23G90 内核完成 101 个编译单元及链接。模式 5 仍是显式验证配置。

## 23G90 真机对照

- 复用 System03、Boot、Stage1、Wi-Fi、辅助卷和 1021 字节展开命令行，只替换 RAM 载荷内核。Windows 与 WSL 的载荷回读通过。PLQ110 启动后，USB 双向各 64 KiB 校验通过，Wi-Fi 成功关联。
- iOS 充电控制器快照可用，系统在同一 SDP 口确认外接电源、约 4.9 V 和 500 mA 稳定输入，IORegistry 持续报告 `Not charging`、`IsCharging=0`。SN28Z729 仍保留独立的电芯净电流、SOC 与 Qmax 样本。此次实机确认了充电状态的取值路径和旧 `Discharging` 映射的修正，尚未实现 Android 的 `Charging` 行为。
- 返回后，Android 完成启动并重新绑定原厂 `sn28z729-battery`，相同 SDP 口再次报告 `Charging`。原厂启动日志捕获到 `OVERRIDE_VOTER`、`BATT_TEMP_VOTER` 触发了成功的输出解除挂起，`SPEC_VOTER` 设定了 500 mA 输入限流，随后将 FCC 调到 600 mA。这是原厂在启动时主动应用策略的实机证据，尚未单独证明是哪一项决定了本次 HakiOS 状态。宿主归档了 27 份 CRC 校验的控制台快照。
- 本轮观察器只保留映射后的充电状态。需要把原厂 Android 与 HakiOS 的同次 CHGR 原始阶段、充电模式、输出使能、挂起、FCC 和 FV 读回逐项对齐，再确定缺失的启动或恢复动作。原厂的输入限流、输出使能和 FCC/FV 来自不同的投票链路，必须按实际驱动条件分析。此次运行未进行充电配置写入。[原厂输入与输出投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L2789-L2939) · [FCC 与 FV 接口](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8450-L8512)
