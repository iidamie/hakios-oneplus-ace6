# haptics-01 · PMIH010X 触感驱动

Ace 6 PLQ110 使用 PMIH010X 的 HAP530 HV。首轮实现接收现有 HakiosAudio Actuator 的 48 kHz 单声道 PCM16，复用 K90 的载波加权包络算法，以 PLQ110 的开环周期驱动正弦波。保留 OnePlus 的开环刹车配置和播放电源状态检查。

## 硬件参数

| 项目 | PLQ110 来源或读值 |
| --- | --- |
| 芯片版本 | 原厂 Android 日志报告 HAP_CFG 5.1、HAP_PTN 5.1、HBoost 1.1 |
| SPMI | 总线 0、EE 0，PPID 0x7f0、0x7f1、0x7f2，运行时根据 APID 表确认权限 |
| 工作周期 | 设备树给出开环 5882 µs，按 5 µs 硬件步进写入 5880 µs。该设备当前 Android 校准读值为 5776 µs（173 Hz） |
| 直驱电压 | 原厂设备树和运行态 vmax 均为 1260 mV，50 mV 硬件步进对应 1250 mV |
| 刹车 | 开环正弦，设备树序列 ff 3f 1f |

驱动保留 HBoost 的硬件跟随路径。开始播放之前核对写权限和待机状态，保存本次会修改的寄存器。停止时检查刹车完成和 HPWR 关闭，再恢复寄存器。退出在停驻其他 CPU 前关闭新提交，硬件状态未确认时走平台复位路径。

## 验证

- 宿主 ASan/UBSan 覆盖 PCM 分段、静音、队列上限、所有启动及停止传输位置的单次失败、刹车超时和状态恢复。
- 首次 RAM 启动在探测清理中触发内核 panic。PLQ110 报告 896 个 APID，原实现套用了 512 项上限。拒绝探测后，清理代码尝试解除由 XNU 标为永久的 MMIO 映射。修复后按 PLQ110 v7 映射窗口接受最多 1024 个 APID，使用可解除的映射接口，宿主覆盖 896、1024 及越界值。
- 候选载荷通过显式参数 `ace6_haptics=2` 开启播放，`ace6_haptics=1` 只探测。复用现有 System03、Boot、Stage1、辅助卷、identity 及 Wi-Fi 产物。
- 修订版在 PLQ110（System03，23G90）进入桌面。XNU 读回 HAP 版本 5.1/5.1/1.1，AP 持有三个通道，`/dev/hakios-haptic` 创建成功，USB 双向各 65,536 字节通过。用户试用时未感到震动，日志未见非零 PCM 或 HPWR 播放确认。设备随后回到 Android A 槽，退出阶段未取回最终日志。
- 对照 K90 已验证的 Actuator HAL，System03 原 HAL 只有同名设备，缺少 `ssrc`、`ssc#`、`mute`、`vold` 等执行器属性。修订后提供 `pact` 数据源和双声道输出格式，按 K90 的做法选取峰值较高的声道，送入内核的单声道接口。驱动启动后在 IOResources 发布 `AHSFirmwareReadyNotifier`，并将注册结果写入运行日志。扬声器和麦克风沿用现有 HAL 路径。
- 包含 HAL 路由修订的内核完整构建通过 86/86，arm64e HAL 构建通过。宿主另验证了 `pact` 的读写、静音、增益、数据大小检查和返回的时钟属性。真机仍需验证系统触感启动、实际反馈和正常停止。

[K90 波形处理](https://github.com/iola1999/hackios-xnu-kernel/blob/e39199a5dfb9c5777d8d75b21d2375db83d5c065/xnu/files/bsd/dev/annibale/annibale_haptic_stream.inc) · [K90 Actuator HAL](https://github.com/iola1999/hackios-xnu-userland/blob/59b3bdde7aea556b401a0c230d8cf8a411ec2535/userland/src/services/audio_plugin_actuator.inc) · [OnePlus SM8750 驱动源码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/tree/b8d60e4ca773ae7ffcfa62fe9611f2454561b556)
