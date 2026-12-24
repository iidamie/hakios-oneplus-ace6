# PLQ110 定位请求的 workloop 与写入错误

设备为 PLQ110，系统基底为 23G90。motion-19 复用 motion-18-r2 的 System03、Boot、Stage1、内核、Wi-Fi、运动桥和启动参数，只更新 RAM 辅助卷中的诊断库。USB 双向各 65,536 字节通过。

## 设置请求与服务端等待

Preferences 进程已启动并发起三笔 getLocationServicesEnabledWithReplyBlock: 查询。设置主线程停留在定位服务同步 XPC 回复等待中。因此现场表现为设置界面无法显示，日志没有显示 Preferences 在启动阶段崩溃。

locationd 接收自 WirelessRadioManagerd 的一笔请求已确认是 getTechnologiesInUseWithReplyBlock:。CLInternalService 调用 syncgetActiveTechs: 后进入 dispatch_sync_f_slow，线程停在 __dispatch_event_loop_wait_for_ownership 的 workloop 等待路径。请求没有在采样窗口内返回。

同一时段另一个 locationd 线程停在 CLHarvesterService beginService 下游的同步 Mach 消息等待。当前栈样本没有记录 workloop owner 与队列地址，不能据此确认该线程持有了请求所等待的队列。

motion-19 使用的内核源码包含 NOTE_WL_DISCOVER_HINT 处理，打包内核中 _filt_wlupdate 也可见对应标志位分支。当前线程仍停在队列所有权等待中，因此不能以缺少该事件标志处理作为已确认根因。官方 common 分支在 2026-12-19 的提交记录已包含相同的处理改动。[官方 HakiOS 内核提交](https://github.com/oosexgang/hakios-xnu-kernel/commit/af2c28996adea7dabcc63fe323a8170e1e8b9dd3)

## locationd 写入异常

locationd 对 allSecondaryCombined 的一次 Foundation 文件写入收到 POSIX EFAULT，随后进程以 SIGABRT 退出并重启。诊断记录显示文件以追加方式打开，异常时文件大小为零。motion-19 未记录 NSData 长度、缓冲区映射和范围，因此不能判断 EFAULT 来自用户缓冲区、系统调用还是存储路径。

设置请求等待和文件写入失败发生在同一启动阶段，但现有日志不能证明两者共享根因。系统定位设置和指南针仍未修复。

## 后续取证

motion-20 只扩展本地 RAM 诊断辅助卷，采集 workloop 等待线程的队列 owner 字段，并记录精确调用点写入的 NSData 长度及只读虚拟内存映射信息。它复用既有内核与 System03，不改定位授权状态，不输出文件内容。宿主编译、APFS 回读和 XNUP 条目核对通过，真机结果待采集。
