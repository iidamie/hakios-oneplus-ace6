# PLQ110 定位服务依赖的 IOKit 注册与返回状态

复核 [motion-24](motion-24.md) 和 [motion-25](motion-25.md) 在 PLQ110 23G90 上的启动日志，并核对 motion-25 实际链接的 `MiniFairPlay.cpo` 与本地 XNU 源码。本轮未新增真机启动。

## 服务发布与客户端打开

Ace 6 `GenericARMPE` 调用 `MiniFairPlayStart()`。驱动将服务附加到 `IOResources`，设置用户客户端类和服务名，再调用 `registerService()`。`the service is up` 打印在调用之后。由于 `registerService()` 返回 `void`，单凭这条日志无法确认进程是否匹配到该服务。两轮均有同一 `fairplayd.H2` 进程打开客户端成功并进入外部方法的记录，确认本次 IOKit 匹配和客户端创建已完成。

`0xe00002c7` 对应 `kIOReturnUnsupported`。XNU 的五参数 `IOService::newUserClient()` 先调用四参数版本，后者的默认实现返回该值。调用随后继续按用户客户端类创建对象。两轮日志均先记录四参数回退值，再记录五参数调用返回 `0`。因此客户端打开阶段已走完，回退值无法解释本次退出。

同一进程另有三次 bootstrap 签入，其中一个端口与后续定位请求的 `com.apple.fairplayd.versioned` 目标匹配。签入记录早于 IOKit 打开记录。签入确认了接收权交接，服务开始处理请求仍需取件或回复记录。

## 退出前的最后可见事件

两轮的完整启动快照都按 `22 → 23 → 21` 记录 IOKit 方法入口，随后记录 `fairplayd.H2` 以状态 0 进入退出流程。驱动在 `externalMethod()` 入口打印方法号，日志未包含这三笔调用的实际返回状态。`21` 是最后一条方法入口记录，现有证据无法判断这一笔是否失败，也无法区分内核返回错误与进程在方法返回后退出。motion-25 定位请求在服务退出后进入回复等待，采集未见取件或回复。

## 宿主验证

在本地用 motion-25 的 arm64e XNU 编译配方构建了 `IOUserClient::callExternalMethod()` 诊断对象。诊断只匹配目标进程和客户端类，最多记录 16 笔调用的入口和实际返回状态，关联字段为时钟、进程、线程及方法号。补充记录位于原调用的锁区间外，保留原派发、返回值和对象导出符号。宿主编译和导出符号对照通过，诊断尚未打包或上机。定位授权、服务配置及回复行为维持原样。
