# battery-36 · PLQ110 SDP 受电状态与充电限制读回

`ace6_battmgr=6` 在同一轮内核对 USB 输入、Type-C 受电状态、充电器状态和限制读回。资格模式保持只读。

## 实现

- 从已有 OEM 寄存器应答同时解析 CHGR 和 Type-C 状态机。确认 CC 已挂载并完成去抖、当前电气角色为 sink，再用同轮 CID 和 reverse-charge 状态交叉核对。Type-C 字段缺失或损坏时保留独立的 CHGR 结果，受电资格保持未知。本轮对 WATER 候选位的无条件故障映射在 `battery-50` 修正，湿度改由原厂独立 GET 判定，VBUS_ERROR 继续阻断。[状态映射修正](../analysis/battery-50.md)
- 使用 PM8550VS GPIO6 的实时读回确认放电路径的 AP 写权限、引脚配置和实际低电平。缺失、配置不符或正在放电时拒绝生成充电启动计划。
- 单独读取固件的 AUTH／HMAC、ICL、充电器输出使能、FCC 和原始 FV。每轮清空可选读值，USB 通知后丢弃被打断的采样。PLQ110 原厂使用 SN28 的 AP 认证，ADSP 读值用于对照。iOS 仍由独立 CHGR 阶段发布实际充电状态。

## 原厂对照

- 已保存原厂 SDP 启动时的 `0x2b09=0x63` 和 `0x2b0b=0x29`。本轮 Android UCSI 也报告 sink，接口为 SDP，ICL 为 500 mA。读取时电池处于 100%／`Full`。该状态没有覆盖充电从禁用进入恒流的场景。[Qualcomm Type-C 寄存器定义](https://android.googlesource.com/kernel/msm/+/7313d41a7d228987888a2600e85159118da39b09/drivers/power/supply/qcom/smb5-reg.h#365) · [原厂有线充电启动链](../analysis/battery-29.md)
- 从 PLQ110 原厂系统的 `vendor.oplus.hardware.charger-V12-service` 核对了 `CMD_DEC_CV_DOWN_OBTAIN` 数据来源。UFS 分支从 `oplusreserve1` 分区内偏移 `0x48a51f` 读取 28 字节，校验 `cycle_cv_down` 标签，再将循环计数、FV 降额、VCT 修正交给内核。真机读到 `200 / 20 mV / 120 mV`，与本轮原厂日志的 `4530 - 20 = 4510 mV` 一致。`dec_delta=0` 是另一项调整量。记录和原厂二进制留在本地。[OnePlus 原厂降额实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L2247-L2315)

## 验证及剩余工作

- Clang 和 GCC ASan／UBSan 通过 PMIC 协议和轮询回归，覆盖应答分片、Type-C 角色与故障、短报文、可选属性拒绝或超时、拔插与旧读值清理。SN28、IOKit、SMC、USB-C 温控、GPIO 和命令行回归通过。XNU 编译链接完成 103／103 单元。
- 原厂降额记录所在分区属于 UFS LUN 5。HakiOS 当前未提供对应分区的只读读取接口。接入时按 GPT 校验分区、标签和数值边界，复用原厂降额状态机。AP 侧原厂电池认证、有效充电投票、热保护及退出路径仍待接入。充电使能需要这些条件同时成立。
- 未生成 XNUP，未启动 HakiOS，未向充电器、Type-C 控制器或放电 GPIO 写入。下一次集中验收需覆盖有实际充电需求时的 ICL、FCC、FV、输出使能、CHGR 阶段和电池电流，再测拔插停充及返回 Android。
