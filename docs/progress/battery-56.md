# battery-56 · DCP 硬件 FCC 读回

## 验收对象

`battery-55-r3` 已观察到 DCP 恒流、2000 mA ICL 读回和最高 613 mA 的电池净充电。该轮 AP 请求 FCC 2200 mA，GLINK 属性仍返回 6500 mA。原厂固件的 GLINK GET 读取聚合项，独立的充电器 FCC 配置位于 SID 7 `0x2656`，每档 50 mA。此前 SDP 实测读到 `0x0c`（600 mA），同时 GLINK 属性仍返回 6500 mA。DCP 的硬件读回需要在同一接入会话里与已应答的 AP 请求核对。[DCP 真机结果](battery-55.md#plq110-真机复测) · [FCC 寄存器分析](../analysis/battery-51.md)

## 宿主准备

在已通过 USB 重枚举的 r3 内核上重编一个电池单元。仅在完整的接入状态采样确认输出使能后，通过 SPMI observer 读取 `0x2656`。记录 AP FCC 请求与 ACK、GLINK FCC、硬件 FCC、有效 ICL、FV 和 CHGR 状态，并用现有 Wi-Fi 电量计样本关联实际电流。诊断源与载荷保存在本地，正式驱动源码沿用已验证版本。[USB 基线](usb-reenum-01.md#r3-真机验收)

Clang 和 GCC ASan／UBSan 均通过 SDP 及 DCP 状态机、AICL、保护和 IOKit 发布回归。其余链接对象及顺序沿用 r3。Windows 与 WSL 的 XNUP 读回通过，只有内核条目变更。沿用 System03、Boot、Stage1、Wi-Fi 和遥测辅助卷。展开后启动参数为 1021／1023 字节，保留模式 8 和手动五指返回。

## 真机待验

上次 USB 重枚举测试在 SOC 100% 时捕获到 DCP 类型，充满保护保持输出关闭。本轮准备载荷时，原厂 Android 报告 SOC 98%，设备留在 Android。待电池有充电余量后，从电脑 USB 启动，换接原厂充电器捕获恒流读数，再换回电脑复测双向 USB，最后五指返回。应按当时实际 FCC 请求比较硬件读数。若 ACK 为 2200 mA，`0x2c` 对应该档位。

## 后续 QC 协议调查

同机原厂充电模块的反编译与指令核对显示，非 SOCCP 分支经电池 SET 属性 `0x1a` 请求 QC 检测和定压。值 `0` 发起检测。原厂 HAL 接受 QC 2.0 版本的 5000、9000、12000 mV 请求，等 350 ms 读取 VBUS，并根据实测电压回落。该入口对 QC 3.0 版本参数返回 `EINVAL`。原厂设备树配置 QC 输入上限为 2000 mA。用户的原厂充电器在现有记录中以 DCP 接入，仍需确认 Android 在相同充电器与线缆组合下的实际协议选择。QC 状态机尚未接入。
