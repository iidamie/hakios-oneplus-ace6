# PLQ110 FairPlay 初始化协议与服务生命周期复核

本轮继续核对 Ace 6 实际 XNU、System03 中的 23G90 用户态二进制，以及 K90 和 NX789J 的公开实现。范围限定在 MiniFairPlay 的服务注册、IOKit 方法参数与返回结构、`fairplayd.H2` 启动退出链路和 `locationd` 的后续 Mach 请求。没有修改定位授权、伪造定位回复或强制保持 FairPlay 服务常驻。

## 源码和既有真机证据

`GenericARMPE.cpp` 调用 `MiniFairPlayStart()`。`MiniFairPlayStart()` 将服务附加到 `IOResources`，发布 `com_apple_driver_FairPlayIOKit`，设置用户客户端类 `com_apple_driver_FairPlayIOKitUserClient`，调用 `registerService()` 后打印 `MiniFairPlay: the service is up`。`fairplayd.H2` 已在 motion-22、motion-25 和 motion-27 真机日志中成功完成 bootstrap 签入并打开该用户客户端，因此服务发现、端口签入和 IOKit 客户端创建均已排除。

当前 `MiniFairPlay.cpp` 的 `externalMethod()` 只做三件事。它将标量输出清零，将 inline 或 descriptor 结构输出逐字节清零，然后返回 `kIOReturnSuccess`。没有按 selector 建立 FairPlay 会话，也没有生成、验证或维护协议状态。

motion-27 的真实调用顺序和参数边界如下。

| selector | 输入结构 | 输出容量 | 返回状态 | 结果内容 |
| --- | ---: | ---: | ---: | --- |
| 22 | 0 | 4 | `0` | 清零 |
| 23 | 0 | 4 | `0` | 清零 |
| 21 | 552 | 552 | `0` | 清零 |

第三次调用返回后约 9.5 ms，同一线程进入 `exit(0)`。这排除了 IOKit 错误路径、服务查找失败和客户端创建失败。退出是用户态初始化完成协议调用后的正常决定。

## 初始化失败的证据范围

`common/components/apple-id/src/inject_store.c` 记录的是 AppleMediaServices 的 `_AMSFairPlayGetHardwareInfo` 调用。该接口需要 24 字节结果。motion-27 中 selector 23 只有 4 字节输出容量，目前缺少两者的调用映射，无法用 AMS 的校验条件确定 `fairplayd.H2` 的具体失败字段。

同一线程在三个 IOKit 调用均返回成功后主动退出。MiniFairPlay 的零填充是最直接的候选因素，仍需把守护进程的退出分支与具体调用关联。返回长度和输出字节的宿主复核见 [motion-30](motion-30.md)。

## 社区项目对照

- K90 的启动策略排除 `fairplayd.H2`，它的历史失败点是服务查找为空。Ace 6 已经实际打开用户客户端，因此不能把 K90 的排除策略当作 Ace 6 的协议修复。
- NX789J 的 `HakiosFairPlayCore` 走另一条完整链路。用户态先注册真实凭证和页表，内核在 `apple_protect_pager` 缺页时解密。该实现证明完整 FairPlay 需要真实密钥材料、注册表和生命周期管理，不能以固定零响应替代协议结果，也不能直接移植为 Ace 6 的 `MiniFairPlay` 返回值。

## motion-29 运行范围

- 宿主 IOKit 输出计数、Clang/GCC ASan/UBSan 用例和 motion-25 物理拷贝回归已通过。
- System03、Boot、Stage1、辅助卷、Wi-Fi 工件和启动参数均复用 motion-27，载荷只替换 IOKit 返回长度诊断对象。
- 本次设备启动完成，USB 双向校验通过，`MiniFairPlay: the service is up` 出现。随后采集窗口只得到启动日志，没有新的 `motion-29-iokit: reply` 或 fairplayd 生命周期事件。采集入口的 WSL/Win32 临时路径问题已修正，但设备在后续有界命令后返回 Android，因此本轮没有把新采集标记为协议验收。
- 既有 motion-27 真机证据仍有效。`allSecondaryCombined` 在 motion-25 和 motion-27 均未复现 `EFAULT`，本轮没有修改物理拷贝路径，也没有将 FairPlay 退出与该写入错误混为同一根因。

## 后续边界

后续取证可关联守护进程的 IOKit 调用返回与退出位置，范围限于调用点、返回码和实际输出长度。
