# PLQ110 定位服务 workloop 持有线程

在 PLQ110 的 23G90 环境完成一次 RAM 启动。复用 [motion-20](motion-20.md) 的 System03、Boot、Stage1、内核、Wi-Fi、运动桥和启动参数，仅替换辅助卷内的两个本地观察库。宿主编译和 APFS、XNUP 回读通过，USB 双向各 65,536 字节校验通过。采集了 126 份日志尾部快照，五指返回后确认 Android 启动完成。

## 已定位的阻塞链

- `WirelessRadioManagerd` 发出的 `getTechnologiesInUseWithReplyBlock:` 经 `syncgetActiveTechs:` 等待 `locationd` 的同一 workloop。在约 1.13、4.01 和 10.09 秒取得一致的队列及 owner 状态。4.01 秒的同批样本也显示 `locationd` 主线程在等待该队列。
- 队列持有线程停在 `CLHarvesterService beginService` 下游的 `CLMescalSigner initInSilo:`。当前 23G90 调用点同步发送并接收 Mach 消息，未设置接收超时。现有采样确认了持有者与等待方的关系，消息接收端、缺少回复的原因以及是否存在循环等待仍待确认。
- 两个 `Preferences` 实例各发出三笔定位服务开关查询。主线程分别在同步 XPC 中等待至少 11 秒和 5 秒，首个实例随后被 `runningboardd` 以 `0x8badf00d` 终止。采样尚未将设置请求逐笔关联到 `locationd` 的具体队列。

## 取证范围

真机采样从 `__dispatch_kq_poll` 的栈帧恢复调用者保存的 `x20`，与 `x26` 和 `kevent_id` 的 `x0` 交叉核对。队列状态有效，日志的直接线程查找仍漏了一个转换步骤。XNU 在 `filt_wlupdate()` 中先清除低两位状态标志，再由 `ipc_entry_name_mask()` 恢复 Mach port 名字的低两位。本轮按该规则离线匹配同批线程端口，确认了队列持有者。补齐转换的观察库已通过宿主编译，端口解码已用本轮日志回放核对，修正版尚未上机。

写入观察库已加载，本轮未捕获 `allSecondaryCombined` 的目标写入或缓冲区映射。[motion-19](motion-19.md) 的 `EFAULT` 与本轮等待链是否同源仍待确认。系统定位授权及回复行为保持原样。定位服务设置和指南针验收仍未通过。
