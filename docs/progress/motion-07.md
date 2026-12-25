# PLQ110 MXG4300 磁力计

原厂 Android 枚举确认 PLQ110 有 MXG4300 校准与未校准两种磁场传感器。原厂 SSC 注册表包含磁力计的工厂校准和板级轴向，后者与 LSM6DSV 配置一致。本轮使用 SSC 的 mag 服务，沿用现有电源、总线和注册表资源。

磁场 XYZ 随加速度和角速度一起进入内核快照。保留 `motion-06` 的双路等待 ABI，用户态可以用同一输入桥读取新旧内核。磁力计收到首个有效样本后才注册 HID 服务，沿用 K90 的 `0xff00/0x000a`、type 21 和微特斯拉单位。当前通过 `ace6_motion=1 ace6_mag=1` 显式启用，订阅请求为 5 Hz。[K90 磁力计实现](https://github.com/iola1999/hackios-xnu-userland/blob/9b525ef/userland/src/services/input26_mag.c)

红魔 10 Pro 与 Ace 6 同为 SM8750 和 23G90。NX789J 的源码可参考 SSC 属性查询、按传感器公布的速率选档和高频 IMU 数据交付。其 AK0991x 与 Ace 6 的 MXG4300 芯片不同，指南针链路还有单独的 HID 和定位服务配置。本轮采用 Ace 6 原厂配置和 K90 的原始磁力计接口。[NX789J 传感器驱动](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/27f726f/patches/xnu-12377/added/bsd/dev/redwood_sensors.c)

## 验证

- Wi-Fi 内核 93 个编译单元通过并链接。arm64e 输入桥和本地三路 CoreMotion 探针编译通过。宿主 ASan/UBSan 覆盖三路 HID 量纲与属性、双路旧接口兼容、样本过滤与失效，以及触摸、按键和输入批处理。
- 复用 `motion-06` 验收时的 System03、Boot、Stage1 与 Wi-Fi 对象。XNUP 和辅助卷回读核对通过，启动参数仅添加 `ace6_mag=1`。CoreMotion 探针保留在本地验收载荷中。
- PLQ110 运行 23G90。首轮三路 SSC 和 HID 均出现首样本，启动时立即订阅的探针三路均为零。复测保持内核、输入桥和启动参数一致，探针记录 SSC 计数，并在流建立后分阶段订阅。复测期间内核计数从加速度 60、角速度 60、磁场 11 增至 525、525、89。三路同时订阅约 10 秒，公开 `CMMotionManager` 收到 35、35、28 个样本，无无效值或时间戳倒退。
- 两次启动的 USB 双向各 65,536 字节校验、Wi-Fi 关联、A830 注册、DPU 首帧、音频 GPR 和 PCM DMA 初始化均通过。首轮手动返回后验证原厂 Android 完成启动。

## 后续验收

- 启动时立即订阅的零样本原因待定。后续用前台应用和可重复的订阅时序核对启动交付与实际采样率。指南针航向、磁场校准精度、三轴方向、融合姿态与自动旋转仍待实机验收。
