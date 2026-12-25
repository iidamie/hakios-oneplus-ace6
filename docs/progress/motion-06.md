# PLQ110 加速度计与陀螺仪 HID 桥接

Ace 6 的 SSC 内核驱动此前已接收真实样本。23G90 的输入桥查询通用驱动的 `hw.sensors` 接口，该接口缺少这两路 SSC 数据。启用 `ace6_motion=1` 后，`backboardd` 的独立线程从 `/dev/annibale-sensors` 读取加速度计和陀螺仪，按 K90 的事件类型、量纲和轴向约定发布两项 HID 服务。[K90 输入服务](https://github.com/iola1999/hackios-xnu-userland/blob/9b525ef/userland/src/services/input26_service.c)

新增的 ioctl 在同一内核锁下等待数据版本变化并一次取回两路快照。服务下线或 SUID 变化会使旧快照失效，驱动停止时唤醒阻塞读者。用户态保留内核记录的 Mach 时间，过滤重复与过期样本，并按 HID 客户端设置的 `ReportInterval` 派发。节流期间仍可查询最新有效快照。SSC 订阅沿用上一轮的 5 Hz 请求值，实际样本率由固件决定。

首轮真机的 SSC 两路均出样，但输入桥打开字符设备返回 `EACCES`。启动配置证实 `backboardd` 以 `mobile` 身份运行，旧节点为 root 所有、模式 `0400`。节点现设为 `root:mobile`、模式 `0440`。第二轮仅替换内核，两项 HID 服务均开始派发，公开 API 随后收到两路连续样本。

## 验证

- 含 Wi-Fi 的 23G90 内核 93 个编译单元全部通过并链接，arm64e 的输入桥和本地 CoreMotion 探针编译通过。SSC、FastRPC、HID 量纲与时间戳、节流与缓存、触摸按键宿主回归通过。
- PLQ110 运行 23G90。公开 `CMMotionManager` 进程探针在 10.332 秒内收到 62 个加速度样本，在 10.163 秒内收到 61 个角速度样本。两路均无无效值和时间戳倒退。该探针覆盖原始加速度与角速度读取。
- USB 双向各 65,536 字节校验通过。确认 Wi-Fi 关联、A830 注册、SpringBoard 打开 GPU、DPU 锁存首帧、Iris 节点注册、音频 GPR 就绪和 PCM DMA 映射。采集的 34 份复测快照中无内核 panic 记录。手动返回后确认原厂 Android 完成启动且 ADB 在线。
- RAM 载荷复用 `namespace-01` 的 System03、Boot、Stage1、固件、Wi-Fi 对象和 cmdline。辅助卷内的 CoreMotion 探针和 launchd 条目仅用于本地验收。

## 后续验收

- 融合姿态需要完成 SPU 服务的注册、时钟同步与数据接口。待用前台应用核对采样，用六面静置和正负旋转验收轴向与响应，并在解锁方向后验证 Safari 自动旋转。功能当前仍由 `ace6_motion=1` 显式选择。[K90 融合姿态设计](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/b3b1e9e/docs/plan/2026-12-21-p14-device-motion-provider-design.md)
- 原厂 Android 枚举确认 Ace 6 的磁力计为 MXG4300，前置接近传感器为 TCS3720，后置光感为 STK37600。后续适配需要按 Ace 6 原厂配置核对 SSC 服务和校准。
