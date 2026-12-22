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
- 对照 K90 已验证的 Actuator HAL，System03 原 HAL 只有同名设备，缺少 `ssrc`、`ssc#`、`mute`、`vold` 等执行器属性。修订后提供 `pact` 数据源和双声道输出格式，按 K90 的做法选取峰值较高的声道，送入内核的单声道接口。驱动启动后在 IOResources 发布 `AHSFirmwareReadyNotifier`，并将注册结果写入运行日志。
- 包含 HAL 路由修订的内核完整构建通过 86/86，arm64e HAL 构建通过。宿主另验证了 `pact` 的读写、静音、增益、数据大小检查和返回的时钟属性。真机仍需验证系统触感启动、实际反馈和正常停止。
- PLQ110 的 r3 实测进入桌面并通过 USB 双向传输。用户触发系统震动后仍无反馈。日志确认设备节点及就绪通知已建立，未见 Actuator 启动或 HPWR 播放。设备返回 Android A 槽，最终 XNU 日志未取回。

## V53 触感路由

K90 在 `cae6652` 将原机的 `/product/audio/acoustic-id` 接入 loader，并在真机验证了触感虚拟设备建立。Ace 6 的身份生成器原先遗漏该节点。23G90 的 V53AP 源设备树读出 `acoustic-id=8021`，System03 已包含 AID8021 的 `actuator_general` 图和调音资源。

新版 loader 支持从 v2 identity 发布 `/product/audio/acoustic-id`。用 `mkidentity.py --audio --blob` 从本地 V53AP 设备树生成 v2 identity，并与新版 Stage1 一起使用。新版 loader 继续接受现有的 v1 identity。15 项 ASan/UBSan loader 用例和 30 项镜像工具测试通过，覆盖从设备树提取、v2 解码、发布和损坏输入拒绝。Stage1 和两份候选载荷通过打包回读校验。

### R4 真机结果

PLQ110（23G90、System03）的 R4 诊断载荷进入桌面，USB 双向各传输 65,536 字节。CoreHaptics 成功初始化、启动和播放，Actuator HAL 打开设备并收到非零 PCM，单次播放的峰值为 3670/32768。与 R3 相比，声学 ID 接入后系统触感已能送达 HAL。

直驱探针向设备节点写入 18,000 帧 PCM。用户确认有震感，手动触发时也有反馈。已取回的日志无 HPWR 驱动确认，HAL 客户端也未返回 VAD 端口清单。设备在定时退出请求后回到 Android A 槽，最终固件日志未取回，复位原因和驱动退出未得到验证。

内置扬声器已在此前的真机测试中验证播放，R4 未单独复测。Ace 6 的内置麦克风采集链路尚未接入。

[K90 声学 ID 接入](https://github.com/iola1999/hackios-xnu-kernel/commit/cae66523962ea34c485e8f200bcd0e82e0886c5f)

[K90 波形处理](https://github.com/iola1999/hackios-xnu-kernel/blob/e39199a5dfb9c5777d8d75b21d2375db83d5c065/xnu/files/bsd/dev/annibale/annibale_haptic_stream.inc) · [K90 Actuator HAL](https://github.com/iola1999/hackios-xnu-userland/blob/59b3bdde7aea556b401a0c230d8cf8a411ec2535/userland/src/services/audio_plugin_actuator.inc) · [OnePlus SM8750 驱动源码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/tree/b8d60e4ca773ae7ffcfa62fe9611f2454561b556)
