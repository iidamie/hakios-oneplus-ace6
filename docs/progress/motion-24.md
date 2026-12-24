# PLQ110 定位服务 Mach 发送阻塞

在 PLQ110 的 23G90 环境完成一次 RAM 启动和 USB 双向各 65,536 字节校验。采集 168 份快照，五指返回后确认 Android 启动完成。复用 [motion-23](motion-23.md) 的 System03、Boot、Stage1、辅助卷、Wi-Fi 工件和启动参数。宿主回读确认 XNUP 仅内核条目变化。打包前按原生 `locationd` 的二进制摘要、调用指令及常量核验了 `msgh_id=1203` 和 24 字节的发送长度。

## 已确认的调用链

1. `fairplayd.H2` 通过 bootstrap 签入取得服务端口，随后以状态 0 进入退出流程。同一端口标识对应 `com.apple.fairplayd.versioned`。
2. `locationd` 的 `CLMescalSigner` 请求通过 Mach 头部复制和验证。进入发送时，上述端口由 PID 1 的 `launchd` 持有，服务标记为节流，队列里已有六条消息。`WirelessRadioManagerd` 的 `getTechnologiesInUseWithReplyBlock:` 查询在另一线程等待 workloop，队列状态和同批线程端口匹配到同一个发送线程。
3. 发送在 `locationd` 开始退出后以 `MACH_SEND_INTERRUPTED` 返回。对照 XNU，该返回码在发送队列等待被中断时产生，组合调用在发送失败时跳过接收。整轮未出现该请求的接收端取件、发送线程进入回复等待或回复送达事件。此前定位到的 `_mach_msg` 阻塞在这次复现中发生于发送阶段。
4. `locationd` 重启后再次出现 ID 1203 的成功 copyin。追踪器只对第一笔调用建立端口和消息关联，因此第二笔的发送结果未验证。两个 `Preferences` 实例的定位查询均采到至少 11 秒的同步等待，首个实例由 watchdog 终止。

## 启动依赖与写入异常

[motion-22](motion-22.md) 已从实际载荷核实 `fairplayd.H2` 的 `KeepAlive=false` 和 600 秒重启节流。motion-24 进一步确认，原生定位服务确实请求该工作的 Mach 端口，且请求发生在服务进程退出、端口由 `launchd` 持有并标记节流之后。已确定本次消息未得到回复的直接原因。`fairplayd.H2` 早退出的触发条件及节流解除后的行为仍待验证。

首次 `locationd` 退出前另有 `allSecondaryCombined` 写入 `EFAULT`。异常后观测到 60 字节缓冲区由 16 KiB 的可读 VM 区域覆盖，写入系统调用发生时的映射状态仍未知。退出与发送中断相邻，写入异常在 Mach 请求已进入发送后发生。本轮保持原生定位授权、服务配置和回复行为。
