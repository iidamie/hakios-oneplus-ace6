# PLQ110 FairPlay 初始化与定位同步阻塞源码分析

本轮在 PLQ110 23G90 上复用 motion-25 的 System03、Boot、Stage1、辅助卷、Wi-Fi 工件和启动参数，只替换三份内核诊断对象。诊断记录 MiniFairPlay 每次外部方法的真实 `IOReturn`，记录 `fairplayd.H2` 的退出线程，读取服务端口队列上限，并补齐 workloop owner 的端口解码。系统授权、定位回复和服务配置均保持原样。

## 实际源码结论

### MiniFairPlay 没有实现 FairPlay 协议

`common/drivers/iokit/MiniFairPlay.cpp` 的 `start()` 只发布 `com_apple_driver_FairPlayIOKit` 服务。`externalMethod()` 对标量输出和结构输出清零，在输出描述符可准备时逐字节写零，随后返回 `kIOReturnSuccess`。代码没有生成或验证 FairPlay 会话数据，也没有按 selector 21、22、23 实现协议状态机。

`GenericARMPE.cpp` 的 `MiniFairPlayStart()` 与实际链接对象、System03 中的 `fairplayd.H2` 可执行文件均已核对。真机上 `fairplayd.H2` 成功打开 IOKit 客户端。motion-27 记录的三次调用全部真实返回 0，顺序为 selector 22、23、21。最后一次返回后约 9.5 ms，同一线程调用 `exit(0)`。因此服务发现、客户端创建和方法派发已经完成，退出发生在协议调用完成之后。结合输出始终为零的源码，当前最直接的根因候选是 FairPlay 初始化收到无效的协议结果后主动结束。守护进程内部的私有判断尚未从二进制中完全恢复，不能把主动退出条件写成已证明的单一分支。

### 服务退出后留下不可服务的 Mach 端口

System03 辅助卷中的 `fairplayd.H2` 可执行文件与 23G90 原版逐字节一致。实际任务只增加了 `StandardOutPath`、`StandardErrorPath`，并将 `KeepAlive` 设为 false、`ThrottleInterval` 设为 600。四个 `MachServices` 均存在，未发现重复注册。motion-27 看到三次 bootstrap 签入，其中一个端口与 `com.apple.fairplayd.versioned` 请求目标匹配。

`locationd` 的 `CLMescalSigner initInSilo:` 线程发送消息 ID 1203 时，目标端口由 PID 1 `launchd` 持有，服务标记为节流，队列计数为 6、队列上限为 6。发送阶段没有返回记录，也没有目标端取件记录。XNU 的 `ipc_mqueue_send()` 在队列达到 `imq_qlimit` 时进入发送等待，服务端退出或端口迁移只会在端口状态改变时唤醒等待者。当前配置让已经退出的 `fairplayd.H2` 端口继续由 launchd 持有，并把下一次重启延后到 600 秒，放大了这条同步等待链。

### workloop owner 与 Mach 发送线程是同一线程

`bsd/kern/kern_event.c` 的 `filt_wlupdate()` 先清除 workloop 状态低两位，再调用 `ipc_entry_name_mask()`。实际链接的 `ipc_entry.o` 将该函数编译为 `orr w0, w0, #3`。motion-27 队列状态的 owner bits 为 `0x1200`，恢复为 Mach 端口名 `0x1203` 后，与发送 ID 1203 的 `locationd` 线程 432 匹配。

同批栈样本显示，locationd 的 `CLInternalService getTechnologiesInUseWithReplyBlock:` 线程在 `__dispatch_sync_f_slow` 等待该 workloop，线程 432 则停在 `_mach_msg`、`CLMescalSigner initInSilo:`。无线服务请求和定位服务初始化因此共享同一条被占用的串行工作路径。

### 设置卡死是同步 XPC 没有返回

motion-27 的两个 `Preferences` 进程各发出三笔 `getLocationServicesEnabledWithReplyBlock:` 查询。每个进程的主线程从 2 秒到 11 秒的 10 份栈样本完全一致，均为 `PrivacySettingsUI` → `CoreLocation` → `Foundation` → `xpc_connection_send_message_with_reply_sync` → `mach_msg2_trap`。观察期内没有对应的 `client-query-return`，两个进程都在 11 秒后保持等待，首个进程随后由 watchdog 以 `0x8badf00d` 终止。

同一轮 `locationd` 的服务端解码记录中，前 8 笔返回，第 9 笔是 `WirelessRadioManagerd` 的请求，未记录与两个 `Preferences` 进程对应的服务端解码。由此可以确认设置卡死是同步定位查询没有完成，但现有证据尚不能把 Preferences 的每一笔 Mach 消息映射到具体服务端队列条目。

## motion-27 真机结果

- 目标设备为 PLQ110，系统为 23G90。RAM 启动使用 `loader_return_after=0`，USB 双向各 65,536 字节校验通过，220 份控制台快照完成，返回 Android 后 `sys.boot_completed=1`。
- `fairplayd.H2` 的 selector 22、23、21 均进入和返回 0。退出系统调用和 `exit-enter` 均来自同一线程，退出状态为 0。
- `locationd` 的 `allSecondaryCombined` 目标写入观察到 19 组进入和正常返回，没有 `EFAULT`、异常标记、`SIGABRT` 或进程重启。
- `locationd` 的请求 1203 记录 `queued=6 qlimit=6 throttled=1`，未记录发送返回、取件或回复。
- 两个 Preferences 进程共 20 份主线程等待样本，均停在同一同步 XPC 栈。设置 watchdog 终止记录已保存。

构建输入、完整 cmdline、对象替换清单和摘要位于工作区本地的 `build-env/platform-qualification/ios26-work/motion-27-device-build-record.json`。原始控制台和运行记录留在未跟踪的本地目录。System03 沿用 [motion-25](motion-25.md) 的摘要，没有重复构建。

## 与社区项目的对照

K90 的当前启动策略排除 `fairplayd.H2`，其历史记录中的失败点是 IOKit 服务查找。Ace 6 已确认 IOKit 服务查找和客户端创建成功，因此不能直接把 K90 的服务排除策略当作 Ace 6 的根因修复。NX789J 的 `gps_t116.md` 记录了 `locationd` 同步 XPC 环路和受限服务任务的处理经验，但其 `locationd` 精简任务与 Ace 6 当前原版任务不同。两者可用于后续比较服务生命周期，不能替代 Ace 6 的实际协议实现。

## 后续切入点

1. 以 `fairplayd.H2` 的三个实际 selector 为入口，恢复原生 IOKit 方法参数和返回结构，先在宿主建立协议状态机回归，确认哪些字段决定守护进程主动退出。
2. 在不伪造定位授权或回复的前提下，修复产生无效 FairPlay 响应的组件。确认服务能够持续接收并回复后，再复测 locationd 的请求 1203、无线服务查询、设置同步查询和指南针。
3. 继续保留 `allSecondaryCombined` 的物理拷贝修复。motion-27 已验证该写入不再出现 EFAULT，本轮没有修改该路径。

本轮没有把 FairPlay 协议补全或定位服务标记为已修复。当前已确认的是 MiniFairPlay 的零响应实现、fairplayd 的主动正常退出、退出后端口队列达到上限，以及由此形成的同步等待链。
