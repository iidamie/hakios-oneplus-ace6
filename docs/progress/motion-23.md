# PLQ110 定位服务 Mach 生命周期采集

在 PLQ110 的 23G90 环境完成一次 RAM 启动及 USB 双向各 65,536 字节校验，采集 245 份快照。五指返回后确认 Android 启动完成。复用 motion-21 的 System03、Boot、Stage1、辅助卷和启动参数。宿主回读确认 XNUP 仅内核条目变化。临时内核只观察 Mach 生命周期和头部元数据。

## 真机结果

- `WirelessRadioManagerd` 进入 `locationd` 的 workloop 等待，采到约 1.03、4.07 和 10.16 秒。同批端口复核确认线程 679 持有队列，其栈再次落在 `CLHarvesterService → CLMescalSigner → _mach_msg`。
- `fairplayd.H2` 完成三次 bootstrap 签入对应的接收权交接，随后以退出状态 0 进入退出流程。`fairplaydeviceidentityd` 和 `promotedcontentd` 也有签入记录。没有将这些接收端与目标调用关联的端口记录，无法确认哪个进程是目标接收方。
- 两个 `Preferences` 实例各发出三笔定位服务查询，主线程均采到至少 11 秒的同步回复等待。首个实例被 watchdog 以 `0x8badf00d` 终止。
- `allSecondaryCombined` 的目标写入本次正常返回，未记录 `EFAULT`。同一次启动仍复现了定位查询卡死。

## 采集缺口

本轮追踪误用 Mach 头的 `msgh_bits` 作为请求 ID。复核 23G90 `locationd` 的调用点和只读常量后确认，`msgh_bits` 为 `0x1513`，实际 `msgh_id` 为 1203。进程与签入记录有效，目标 RPC 的发送结果、取件和回复事件未捕获。补齐 ID 的追踪对象已用原 XNU 工具链编译，尚未打包上机。

定位授权、原生服务配置和回复行为保持原样。设置卡死仍可复现，消息接收端与无回复原因仍待确认。
