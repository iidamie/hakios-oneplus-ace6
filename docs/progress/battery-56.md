# battery-56 · DCP 硬件 FCC 读回

## 验收对象

`battery-55-r3` 已观察到 DCP 恒流、2000 mA ICL 读回和最高 613 mA 的电池净充电。该轮 AP 请求 FCC 2200 mA，GLINK 属性仍返回 6500 mA。原厂固件的 GLINK GET 读取聚合项，独立的充电器 FCC 配置位于 SID 7 `0x2656`，每档 50 mA。此前 SDP 实测读到 `0x0c`（600 mA），同时 GLINK 属性仍返回 6500 mA。DCP 的硬件读回需要在同一接入会话里与已应答的 AP 请求核对。[DCP 真机结果](battery-55.md#plq110-真机复测) · [FCC 寄存器分析](../analysis/battery-51.md)

## 宿主准备

在已通过 USB 重枚举的 r3 内核上重编一个电池单元。仅在完整的接入状态采样确认输出使能后，通过 SPMI observer 读取 `0x2656`。记录 AP FCC 请求与 ACK、GLINK FCC、硬件 FCC、有效 ICL、FV 和 CHGR 状态，并用现有 Wi-Fi 电量计样本关联实际电流。诊断源与载荷保存在本地，正式驱动源码沿用已验证版本。[USB 基线](usb-reenum-01.md#r3-真机验收)

Clang 和 GCC ASan／UBSan 均通过 SDP 及 DCP 状态机、AICL、保护和 IOKit 发布回归。其余链接对象及顺序沿用 r3。Windows 与 WSL 的 XNUP 读回通过，只有内核条目变更。沿用 System03、Boot、Stage1、Wi-Fi 和遥测辅助卷。展开后启动参数为 1021／1023 字节，保留模式 8 和手动五指返回。

## PLQ110 真机结果

上次 USB 重枚举测试在 SOC 100% 时捕获到 DCP 类型，充满保护保持输出关闭。本轮在 Android 报告 SOC 97% 后启动 23G90 System03，换接充电器时 iOS 报告 SOC 96%。原厂充电器识别为 DCP（`type=9 / subtype=0`），充电资格 `blocked=0`。

| 观测 | 电脑 SDP | 原厂充电器 DCP |
| --- | --- | --- |
| FCC SET 应答 | 600 mA | 2200 mA |
| SID 7 `0x2656` | `0x0c` · 600 mA | `0x2c` · 2200 mA |
| GLINK FCC GET | 6500 mA | 6500 mA |
| ICL 读回 | 500 mA | 2000 mA，AICL 逐档探测完成 |
| 单芯 FV 请求及读回 | 4510 mV | 4510 mV |

DCP 阶段 CHGR `0x2606=0x83`、输出位 `0x2646=1`。Wi-Fi 遥测收到 21 份 DCP 充电快照，12 份电池净电流为正，最高 522 mA。FCC 寄存器验证的是配置值，电量计独立记录整包净电流。

电脑 USB 初次枚举与接回同一 Windows 端口后，均完成双向各 65,536 字节的回读及校验。Wi-Fi 记录了两次 DWC3 会话拆除、重新配置及供电类型恢复为 SDP。

运行态 USB 采集到通过 CRC 校验的退出日志，内含五指保持 1500 ms 的内核记录。随后 ADB 确认 Android 启动完成，SN28Z729 驱动重新绑定。PSCI 重启后未取得 ramoops 副本。

## 后续 QC 协议调查

同机原厂充电模块的反编译与指令核对显示，非 SOCCP 分支经电池 SET 属性 `0x1a` 请求 QC 检测和定压。值 `0` 发起检测。原厂 HAL 接受 QC 2.0 版本的 5000、9000、12000 mV 请求，等 350 ms 读取 VBUS，并根据实测电压回落。该入口对 QC 3.0 版本参数返回 `EINVAL`。原厂设备树配置 QC 输入上限为 2000 mA。用户的原厂充电器在现有记录中以 DCP 接入，仍需确认 Android 在相同充电器与线缆组合下的实际协议选择。QC 状态机尚未接入。
