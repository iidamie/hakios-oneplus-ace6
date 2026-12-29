# usb-reenum-01 · PLQ110 运行态 USB 重枚举

测试设备为一加 Ace 6 PLQ110，系统为 iOS 26.6 23G90 System03。场景为从电脑换接原厂充电器，随后换回 Windows 电脑。

## 真机观察

诊断版在初次枚举时收到 EP0 设备描述符请求并完成配置。第一次拔线后，PMIC 报告输入断开，DWC3 仍保留强制 VBUS valid、设备地址与已配置状态。换回电脑后没有新的 EP0 描述符请求，Windows 报告设备描述符请求失败。

r2 将 PMIC 确认的输入状态接入 DWC3 会话管理。冷启动枚举及双向各 65,536 字节传输通过。换线时 Wi-Fi 记录两次 PMIC 输入断开及恢复，最后恢复 SDP。记录中只有冷启动时的 USB configured，且两次断开附近均未收到会话清理完成记录。电脑未重新发现运行态 fastboot。此结果确认 r2 未恢复枚举，现场记录未确定位于哪条停止指令。测试期间 iOS 继续经 Wi-Fi 回传，随后 ADB 确认 Android 启动完成。

## r3 开发修复

r2 清除 DWC3 Run/Stop 时尚有传输活动，也未在等待 DEVCTRLHLT 时确认待处理事件。OnePlus 同平台的原厂 gadget 停止路径在清除 Run/Stop 前结束活动传输，并在等待停机时继续确认事件。r3 在持有控制器所有权期间停止活动传输、撤销 VBUS valid，随后确认旧会话事件并等待停机。停机后关闭端点和事件 DMA 寄存器，保留同一组 DMA 缓冲区用于重建会话。无法确认停机时保留 DMA 资源。原厂 EP0 在 SETUP 阶段不发送 ENDTRANSFER，r3 同样跳过此阶段的 EP0 传输。[OnePlus 原厂 gadget 实现](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/affd9c73e846c6a0e4c8d564f5baedd448a65570/drivers/usb/dwc3/gadget.c)

宿主模型要求活动数据传输已经结束、待处理事件已经确认才置停机位。Clang 与 GCC ASan/UBSan 均通过 109 项 DWC3 集成检查及相关 USB wrapper、软复位、DMA 和地址映射回归。23G90 内核构建通过 104 个单元。Windows 与 WSL 均通过 XNUP 读回，复用 System03、Boot、Stage1、Wi-Fi 和遥测辅助卷，保留手动五指返回。

## r3 真机验收

PLQ110、23G90 System03 复测沿用 r3 内核与启动参数。测试辅助卷只更新 Wi-Fi 遥测接收地址。初次枚举后，Windows 识别 `ACE6XNU01`，双向各 65,536 字节的校验通过。

| 动作 | Wi-Fi 遥测 | Windows 侧 |
| --- | --- | --- |
| 拔下电脑线 | PMIC 确认输入断开，DWC3 完成会话清理 | 运行态设备消失 |
| 接原厂充电器 | DWC3 启动与端点配置调用均成功，PMIC 报告 `type=9 / subtype=0` | 无数据连接 |
| 拔下充电器并接回原电脑口 | DWC3 再次完成会话清理，启动后收到 `USB configured=1`，PMIC 恢复 SDP | 重新识别 `ACE6XNU01`，再次通过双向各 65,536 字节、CRC 和设备计数校验 |

换线验收完成后，ADB 确认 Android 启动完成，SN28Z729 驱动重新绑定。此次回程未取得可与本轮匹配的 ramoops 退出日志，五指手势的内核记录待核实。

本次验证覆盖空闲数据链路换线及重连后的传输。传输过程中拔线和其他主机、线缆组合待覆盖。
