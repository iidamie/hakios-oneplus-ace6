# CoreAnimation、呈现队列与 DPU 刷新时序

## display-timing-01

### 上游与设备依据

HakiOS `common` 的 `af2c289` 使用 `hakios_display_scan()` 读取帧计数和扫描行。`scanObserve()` 根据扫描行和行耗时还原帧起点，更新模型后由 `scanNextStart()` 预测下一次扫描。`armVSync()` 以该预测设置通知的软件定时器。上游对写入当前扫描缓冲区的路径还按行规划写入。Ace 6 的主路径由 CTL/SSPP 翻转三缓冲，写入时机和缓冲区所有权由硬件锁存及读占用管理。K90 `e39199a` 的通知入口仍按固定周期设置定时器。[HakiOS common 实现](https://github.com/oosexgang/hakios-xnu-kernel/blob/af2c28996adea7dabcc63fe323a8170e1e8b9dd3/drivers/iokit/MiniIOMobileFramebuffer.cpp) · [K90 通知实现](https://github.com/iola1999/hackios-xnu-kernel/blob/e39199a5dfb9c5777d8d75b21d2375db83d5c065/xnu/files/iokit/Kernel/MiniFramebufferUserClient.inc)

官方 `62d1e07` 在下一次合成前探测 `CTL_FLUSH`，尽早释放旧扫描面，并用独立锁保护直接扫描的 IOSurface 所有权。Ace 6 已在等待下一笔 GPU fence 前用 `flip_retire(0)` 探测完成，DPU 从驱动自己的扫描缓冲区取数，GPU 的源 IOSurface 在最后一次读取结束后即可释放。官方的独立翻转锁和 200 µs 让出策略仍未移植。真机记录未表明横滑长帧由这段临界区或扫描面持有引起。[上游翻转生命周期改动](https://github.com/oosexgang/hakios-xnu-kernel/commit/62d1e07b5feb786150de395e1e729948982b8aeb)

OnePlus SM8750 的 `sde_encoder_phys_cmd_te_rd_ptr_irq()` 使用 INTF TE 读指针事件通知 vblank。命令模式的 `sde_hw_intf_get_vsync_timestamp()` 读取 INTF `0x214/0x218`，原厂 `sde_encoder_event_timestamp_adjust()` 用 19.2 MHz 架构计数器计算事件年龄。PLQ110 原厂设备树确认 INTF1 位于 MDSS + `0x36000`，原厂配置支持 1272×2800、120 Hz。原厂源码、设备树和 HakiOS 真机样本共同支持使用该板上的硬件时间戳。[OnePlus INTF 实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/display-drivers/msm/sde/sde_hw_intf.c)

### PLQ110 System03 23G90 对照

RAM 启动复用现有 System03、Boot、Stage1 和辅助卷。只读采集 CTL 翻转退休后的 INTF1 帧号、行号、原始硬件时间戳、架构计数器及 Mach 时间窗口。运行时硬件戳控制寄存器为 `0x21`。架构计数的跨样本测量约 19.2 MHz，Mach 时间换算频率为 24 MHz，按各自的单位求事件在 Mach 时间轴上的落点。

| 观测窗口 | INTF1 周期中位数 | 同一 120 Hz 网格内的 Mach 定时器截止时间 | 横滑长帧 |
| --- | ---: | ---: | ---: |
| 持续亮屏 | 8.28373 ms | 432/432 | 5 |
| 第一次亮屏首帧起 3 秒 | 8.28302 ms | 18/18 | 1 |
| 第二次亮屏首帧起 3 秒 | 8.28333 ms | 34/34 | 1 |

1729 条有效的 INTF1 时间戳中，202 条关联到同一 swap 的合成器定时器。软件截止时间与 `N/120` 秒的差值小于 1 µs。硬件比这条网格每刷新快约 50 µs，持续运行时累计约 6 ms/s 的相位差。未捕获 VSync 通知端口或回调注册，驱动的累计注册计数和通知计数保持零。当前证据支持存在时基差异，表内七个长帧的最长阶段均在 SwapBegin 之前，仍需验证前序呈现或调度反馈是否把该相位差传回帧生产路径。

本轮通过 USB 双向各 65,536 字节校验。记录到两次手动关屏和恢复请求，缺少证明 DCS Sleep In 和 Sleep Out 完整执行的记录。五指返回后确认 Android A 槽启动，最终 UEFI 日志未回收。

### 刷新间隔校准候选

采纳上游从硬件计时推算刷新周期的方式，Ace 6 使用 OnePlus INTF1 的实际硬件戳，启动时校验时钟比例、连续样本和周期。显式设置 `fb_scan=1` 时，只对 PLQ110 的 120 Hz 档用测得周期填充 `IOMFBDisplayRefresh`。采样在服务发布前完成，正常帧提交和 DPU 翻转没有额外等待。校准失败保留原刷新配置。保持三缓冲和多图层的现有所有权机制。由于 23G90 实测没有订阅该驱动的 VSync 通知，候选优先验证刷新属性能否改变合成器的定时器周期。宿主校准测试通过，内核 84 个编译单元构建成功。

第二次 RAM 启动记录到发布周期 8.284557 ms，对应 198829 个 Mach tick。运行期采集到 1933 条有效 INTF1 时间戳，222 条能关联到同一 swap 的合成器定时器，硬件周期中位数为 8.283333 ms。`backboardd` 仍设置 `CA_HEARTBEAT_RATE=120`。完整等待序列中，取到的 638 个不同延迟定时器截止时间全部落在原有 `N/120` 秒网格上，误差均小于 1 µs。回调晚于硬截止的最大值为 91 µs，仍未捕获 VSync 注册。两个方向各 65,536 字节的 USB 校验通过，随后设备回到 Android A 槽。启动器未取回最终 UEFI 日志，返回 1。该候选保存在本地，已撤出开发工作树。

### 合成器实际读取的刷新设置

PLQ110 原厂 Android 的显示服务将 1272×2800 的 120 Hz 模式公布为约 120.00001 Hz。HakiOS 上的 8.283333 ms 是 INTF1 在当前运行配置下的实测命令模式事件周期，约合 120.724 Hz，不能从 Android 公布的模式名推导。OnePlus 命令模式驱动分别处理 TE 读指针与 CTL/PP 完成事件。TE 时间戳可用于对齐刷新相位，翻转退休仍需使用独立的完成条件。[OnePlus 命令模式完成与读指针实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/display-drivers/msm/sde/sde_encoder_phys_cmd.c)

对 23G90 的 QuartzCore 做只读静态核对。显示 heartbeat 初始化先读取 `CA_HEARTBEAT_RATE`，找到时对 `atof()` 的返回值取倒数并缓存周期，因此支持小数且优先于后续的显示时序分支。这解释了保留整数覆盖时只改 IOMFB 属性为何无效。

## display-timing-02

用两轮已有的 PLQ110 23G90 日志复查横滑长帧。选取包含完整唤醒序列、最长睡眠期间最后一次定时器设定晚于睡眠开始至少 8.333 ms，并且能配对前一帧锁存的样本。17 个样本的前一帧均在该次睡眠前已观测到 CTL 锁存。触控在睡眠开始和最后一次设定之间均有坐标更新。

| 数据 | 基线 | 刷新属性校准候选 |
| --- | ---: | ---: |
| 符合筛选条件的横滑长帧 | 5 | 12 |
| 前帧锁存观测至最后一次设定，中位数 | 38.852 ms | 43.176 ms |
| 睡眠开始至最后一次设定期间的触控坐标更新 | 17 | 43 |
| 当前帧进入 `present()` 至入队，最大值 | 30 µs | 20 µs |

这批长等待发生在下一帧交给呈现队列前。按前帧 TE 外推的截止相位落在四个区段，合计分别为 4、3、5、5 次。该样本不足以建立相位差与长帧之间的因果关系。旧日志里 `wait 0` 是固定占位，`depth` 是队列容量，入队到资源就绪间的时间也包含其他阶段。此前关于队列实际无等待的判断撤回。

开发分支上的校准候选参考 HakiOS `common` 的相位校准机制。显式开启 `fb_scan=1`，且使用 PLQ110 的 120 Hz INTF1 命令模式翻转配置时，从硬件 TE 时间戳测量周期，发布 IOMFB 刷新属性。驱动在观察到 CTL 锁存时读取新相位，软件 VSync 定时器用该相位安排后续通知。暂停扫描时清除相位，后续有效采样可重新校准。backboardd 在启动时读取固定刷新属性，用小数 heartbeat 传递实测频率，同时保留显式环境覆盖。周期校准与相位校准分别作用于 heartbeat 和 VSync 通知。两轮既有设备日志中的 VSync 注册计数为零，23G90 的帧生产相位如何受驱动影响仍待验证。CTL 完成仍负责翻转退休。

`touch_lat` 增加入队前实际环形队列占用、被替换帧数、锁获取、消费、IOSurface 就绪检查和 CTL 编程时刻。解析器兼容历史记录，将旧的零占位留空。另有本地定时器追踪内核，可把最终送达的消息与计时器对象、设定世代和线程、取消及重设关联。

宿主回归覆盖刷新周期及 VSync、两种队列深度、合成与缓冲区所有权、日志解析和用户态 heartbeat。完整内核通过 84/84 个编译单元，arm64e 用户态库构建通过。本轮暂停真机验证，新的完整候选及本地单变量对照均待验收。恢复时复用 System03，先核对小数 heartbeat 是否改变实际截止时间网格，再检查活跃横滑和亮屏后的呈现间隔。
