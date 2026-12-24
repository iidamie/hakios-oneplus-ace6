# PLQ110 定位请求复现与采样审计

在 PLQ110 的 23G90 环境完成一次 RAM 启动。复用 [motion-19](motion-19.md) 的 System03、内核、Boot、Stage1 和启动参数，只替换辅助卷内的两个本地诊断库。宿主编译及 APFS、XNUP 回读通过，真机 USB 双向各 65,536 字节校验通过，采集 273 份运行时尾部快照。五指返回后核对 Android 启动完成。

## 复现结果

- `WirelessRadioManagerd` 的 `getTechnologiesInUseWithReplyBlock:` 再次进入 `locationd` 的 workloop 所有权等待，同一调用采到约 1.2、4.2 和 10.0 秒的等待栈。首个 `locationd` 实例之后出现了另一实例的启动日志。采集未取得首个实例的退出原因。
- 两个 `Preferences` 进程各发起三笔定位开关查询，主线程均在同步 XPC 回复中等待至少 11 秒。首个进程被 `runningboardd` 以 `0x8badf00d` 终止。第二个 `locationd` 实例曾完成四笔其他解码调用，采集期间未见匹配设置查询的服务端记录。
- 另一线程再次停在 `CLHarvesterService beginService` 下游的同步 Mach 消息调用。两个等待栈同时出现，队列归属仍缺证据。

## 采样审计

本轮 workloop 样本全部显示 `qread=0`。离线核对 23G90 `libdispatch` 确认 `__dispatch_event_loop_wait_for_ownership` 把队列对象放在 `x20`，但下游 `__dispatch_kq_poll` 将其保存在自己的栈帧，并把当前 `x20` 重用为 `kevent_id` 的第七个参数。采样器误读了内层实时寄存器，得到的零值无法用于判断队列对象或 owner。后续采样应按已核对的调用点，从 `__dispatch_kq_poll` 保存的 `x20` 或其保存队列参数的 `x26` 读取，并交叉核对对应线程。

本轮确认写入观察库加载，采集未见目标 `EFAULT` 或缓冲区映射记录。返回 Android 后按目录只读检查 Data 卷，未找到 `locationd` 或 `Preferences` 的崩溃报告。motion-19 已确认文件写入错误码，实际写入系统调用的地址和长度仍待采集。后续应独立记录原错误，再采集传给写入调用的地址、长度及映射属性，避免映射查询失败遮住原异常。

当前证据确认设置同步等待可复现，尚不足以确定 workloop owner、关联两次 `locationd` 实例的等待链，或认定文件写入错误与设置卡死同源。定位服务和系统指南针仍待修复。
