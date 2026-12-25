# PLQ110 自动亮度服务注册排查

`environment-02` 恢复了自动亮度开关。用户开启后未观察到亮度随照度变化，并确认该轮的后续面板亮度变化来自手动滑块操作。

## 服务注册条件

23G90 `CBABModuleiOS` 在首个环境光服务通过 `0xff00/4` usage 检查后，依次调用 `IOHIDServiceClientGetRegistryID`、`IORegistryEntryIDMatching` 和 `IOServiceGetMatchingService`。回查成功才进入 AABC 初始化。已用本地 23G90 共享缓存确认三处调用目标。MobileGestalt 查的是 IOService 的 usage 属性，开关出现可以独立于这条 ID 回查链路。XNU 的 ID 匹配比较实际 registry entry ID。[Apple IOKit 匹配接口](https://developer.apple.com/documentation/iokit/1514880-ioregistryentryidmatching(_:))

Ace 6 的 SSC provider 和虚拟 HID 由两个入口分别注册，当前没有把二者关联起来。K90 的六轴运动 provider 有跨这两个命名空间的实例，环境光仍走独立注册。NX789J 记录了其屏下 ALS 的面板自发光串扰和独立调亮路径冲突。两者分别提供注册机制与面板差异的参考。[K90 六轴 provider](https://github.com/iola1999/hackios-xnu-kernel/commit/f0ace833c2cb806e29fa89a7d1f48af32839dcb5) · [NX789J 环境光记录](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/983e37628dbc24e7e64622d621de0b0daad4566b/docs/issue_tracker.md)

## PLQ110 / 23G90 验证

- 环境 HID、接近、触控、按键和运动宿主回归通过。诊断辅助卷通过 APFS、XNUP 和摘要回读。内核、System03、Boot、Stage1、Wi-Fi、SSC 配置和启动参数复用上一轮。
- 单次 RAM 启动完成 USB 双向校验。HID 桥计数达到 100 个实际样本及 100 次成功派发，现场日志保留 87 个照度点，范围约 1.4–81.5 lux，质量为 3。
- 连续派发时，`backboardd` 内的 CoreBrightness 记录内置显示的 ALS 尚不受支持或尚未注册，并准备在服务就绪后重试自动亮度设置。采集期间记录到启动时的 DBV 1095，未捕获对应环境光变化的面板请求。
- 仅在首次创建后打印的 HID ID 回查落在 USB 控制台快照之间。已把采集接在 USB 校验完成之后，避免同类启动时序遗漏。当前证据确认 SSC 与派发正常、CoreBrightness 服务未就绪。实机 ID 回查结果及正式修复仍待验证。
