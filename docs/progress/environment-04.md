# PLQ110 环境光 HID 与 IORegistry 注册

## 真机定位

PLQ110 / iOS 23G90 的诊断启动通过 USB 双向校验，返回 Android 前采集了 117 份控制台快照。捕获的 21 次回查均显示，虚拟光感 HID 的 ID 为 `0x1016fdc000003`，而已发布的 `Ace6AmbientLight` 节点 ID 为 `0x100000183`。原生 `IORegistryEntryIDMatching` 对 HID ID 没有匹配结果。同期 HID 桥已成功派发至少 93 个实测样本，CoreBrightness 也已枚举到带该 ID 的光感服务。

23G90 的 CoreBrightness 在找到 `0xff00/4` 光感 HID 后按它的 ID 查找 IOService。这个查询失败时，内置显示的 AABC 初始化不会继续。开关能显示属于 MobileGestalt 对光感能力节点的独立查询。

## 注册修复

- 环境光桥在 HID 枚举读取光感属性时，用事件系统已分配的真实 ID 同步注册物理光感节点的子服务。CoreBrightness 的首次匹配可据此查到该子服务。物理节点继续提供单独的 MobileGestalt 能力属性。
- 绑定归属持有 HID 事件派发权限的调用任务。内核检查 ID 范围和冲突，同一任务重复绑定同一 ID 可重试。任务退出和驱动停止会清理关联。SSC 短时重连期间保留同一服务身份，读数失效和恢复沿用 SSC 样本状态。
- K90 的六轴驱动提供了把虚拟 HID ID 关联到 XNU 服务的先例。Ace 6 使用枚举时已知的实际 ID。NX789J 的屏下 ALS 使用不同面板和传感器布局，前置 TCS3720 继续由 CoreBrightness 处理自动亮度策略。[K90 六轴 provider](https://github.com/iola1999/hackios-xnu-kernel/commit/f0ace833c2cb806e29fa89a7d1f48af32839dcb5) · [NX789J 环境光记录](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/983e37628dbc24e7e64622d621de0b0daad4566b/docs/issue_tracker.md)

## 验证

- `tools/tests/test-ace6-als-registry.py` 在 Clang++ 和 G++ 下通过 ASan/UBSan 回归，覆盖权限、冲突、重复注册、所有者退出、SSC 重连和停机释放。
- 用户态 `tools/test-environment-hid.py` 验证真实 ID 传入、绑定失败重试、provider 就绪前的注册门控和绑定前的事件门控。`tools/test-input.py` 与 `tools/test-motion-hid.py` 通过。
- 23G90 内核构建完成，共编译 96 个单元。真机候选沿用已验收的 USB、Wi-Fi 和其他内核对象，只重链接光感注册链路中的三个对象。复用 System03、Boot、Stage1、SSC 配置和原启动参数。arm64e HID 库编译、APFS 及 XNUP 回读通过。

## 修复候选真机结果

- PLQ110 / iOS 23G90 完成一次 RAM 启动。USB 双向各校验 65,536 字节，采集 52 份控制台快照，随后确认 Android 启动完成。
- 第一条探针在 HID 创建后、属性枚举完成前执行，尚未命中且派发计数为零。枚举完成后捕获的 21 次匹配均返回 `match=1 same=1`。最后一条记录累计派发 94 个样本，捕获的照度范围为 0–63.502 lux。
- 原生 CoreBrightness 确认内置显示 ALS 就绪并重新应用 `DisplayBrightnessAuto`，AABC 报告 `enabled=true`、`active=true`。启用时的可信照度为 `-1`，本次采集未获得后续可信照度。当前载荷的简略 DBV 日志只覆盖最低亮度附近的变化。
- 用户在开启自动亮度后遮挡并照亮前置光感，确认屏幕亮度无可见变化。自动调光未通过验收。日志确认了首次接近事件派发，本轮接近熄屏与恢复仍待确认。
