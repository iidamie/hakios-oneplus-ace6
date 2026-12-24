# PLQ110 定位请求的服务端等待

离线核对 23G90 的 CoreLocation 与原生启动作业。`CLLocationInternalClient` 把定位开关查询发往 `com.apple.locationd.synchronous`。实际 RAM 辅助卷的 `locationd` 作业与原生作业一致，并登记了该服务。`CLInternalService` 的查询处理函数读取开关状态后调用原生回复块。

## 诊断回归及修正

首版诊断库拦截 `xpc_connection_send_message_with_reply_sync` 时遗漏了原 API 的保留返回值约定。编译后的拦截函数把返回对象交给自动释放池，真机上 `locationd` 和 `Preferences` 都在自动释放池清理路径发生 `SIGSEGV`，用户无法打开设置。该次启动的定位验证结果作废。五指返回后确认 Android 完成启动。

修正版 `motion-18-r2` 移除了 C 层 XPC 拦截，保留设置查询入口、服务端连接接受和 Foundation 请求解码观察。System03、Boot、Stage1、内核、Wi-Fi、运动桥和启动参数沿用 [motion-17](motion-17.md)。宿主编译和 APFS、XNUP 回读通过，真机 USB 双向各 65,536 字节校验通过。设置恢复可打开，210 份运行时尾部快照中未再观察到两个进程的启动崩溃。五指返回后确认 Android 完成启动。

## 修正版真机结果

- 启动阶段，`locationd` 接受了多个客户端，并记录至少五笔解码返回。其中一笔原生定位开关查询进入处理函数，随后释放 XPC 事务。
- 随后从 `WirelessRadioManagerd` 收到的一笔请求进入 `-[NSXPCConnection _decodeAndInvokeMessageWithEvent:reply:flags:]`。采集期间未记录该笔请求返回。从这一笔开始，未观察到新的同路径解码入口。该请求的选择子和服务端线程的等待点尚未采集。
- 两次启动设置共观测到七次发往 `com.apple.locationd.synchronous` 的定位开关查询。两次进入定位服务页时，主线程都在同步 XPC 回复等待中停留至少 11 秒，第一次被 watchdog 终止。服务端记录中没有与两个设置进程配对的接受连接或解码条目。

服务端停止记录解码的时间早于设置发起查询。离线核对发现，`WirelessRadioManagerd` 使用的频段与定位技术查询，分别从 `CLInternalService` 同步调用 `CLLocationController` 的 `syncgetActiveGnssBands:` 和 `syncgetActiveTechs:`。现场请求的选择子仍待确认，因此这两条调用目前是待验证路径。

后续取证可在 `locationd` 自身对未返回的解码线程采样，区分卡在 Foundation 解码、具体业务处理函数还是下游同步调用。本轮原生查询处理函数的专用观察未启用，无法判定卡住的请求是否进入 `CLInternalService` 的某个方法。原定位服务和系统指南针问题仍待修复。
