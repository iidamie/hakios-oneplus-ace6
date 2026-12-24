# PLQ110 定位服务 Mach 接收端与启动配置审计

本轮是宿主取证。使用 [motion-21](motion-21.md) 真机日志、同轮 RAM 辅助卷的实际 launchd 任务缓存及原版 23G90 文件。辅助卷 SHA-256 与运行记录一致。

## 现场与配置核对

- 持有 workloop 的线程在 `CLHarvesterService beginService` 下游进入 `CLMescalSigner initInSilo:`。符号化的同步调用点使用 `_mach_msg`，目的端口由调用方传入。真机样本只有调用栈，没有发送成功、接收方或回复事件，因此尚不能区分发送阻塞与接收回复阻塞。
- `locationd` 的实际任务定义与原版一致，定位同步服务的 `MachServices` 条目存在。`WirelessRadioManager`、`fairplayd.H2`、`fairplaydeviceidentityd` 和 `promotedcontentd` 的 `MachServices` 也均保留原版定义。这里核实的是任务配置，进程是否完成接收端注册仍需运行时证据。
- 实际载荷中的 `fairplayd.H2` 将 `KeepAlive` 从 `true` 改为 `false`，并配置了 600 秒的 `ThrottleInterval`。该差异来自现有 `mkjobs.py`。`fairplaydeviceidentityd` 和 `promotedcontentd` 的实际任务去掉了原版 `LaunchEvents`。这些差异影响各自的启动条件，在确认目的进程前不能归为本故障的原因。
- 同轮日志显示 `fairplayd.H2` 与 `fairplaydeviceidentityd` 都曾成功打开对应 IOKit 客户端，快照未记录这两个进程的退出原因。`MiniFairPlay: the service is up` 来自内核驱动的 `registerService()`，证实 IOKit 服务发布。该日志没有提供用户态 Mach 接收端的注册或取件结果。

## 待确认的故障边界

需要将持有线程的同一笔调用与 launchd 的服务注册、目的任务的接收和回复事件关联，并核对目的任务在此期间是否退出。若请求已送达，则继续检查接收线程停在何处。若未送达，则检查任务激活、接收端注册和消息入队。优先采集这些事件的生命周期和状态，不采集消息内容。使用现有快照无法完成关联，复查时设备未连接。本轮未新增真机启动、构建或定位行为修改。
