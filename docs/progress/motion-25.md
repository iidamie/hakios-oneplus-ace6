# PLQ110 定位服务退出链路与冷页写入

本轮复核 [motion-23](motion-23.md) 和 [motion-24](motion-24.md) 的 PLQ110 23G90 真机日志，完成宿主回归和内核构建。真机验收待进行。

## 服务启动、签入与退出

`fairplayd.H2` 成功启动，三次 bootstrap 签入中包含 `com.apple.fairplayd.versioned` 的接收权交接。同一进程成功打开对应 IOKit 用户客户端，随后以状态 0 进入退出流程。`locationd` 发送 ID 1203 时，该端口已由 `launchd` 接管并处于节流状态，队列已有六条消息。这笔调用在发送阶段等待，在 `locationd` 因写入异常进入退出流程后返回 `MACH_SEND_INTERRUPTED`。

原版 23G90 任务的 `KeepAlive` 为 `true`，未指定 `ThrottleInterval`。实际载荷通过现有 `mkjobs.py` 设为 `KeepAlive=false` 和 `ThrottleInterval=600`，Mach 服务定义与原版一致。该配置延后了短命进程的再次启动。现有轨迹能确认端口回到 `launchd` 后的阻塞，仍缺少导致首次退出的初始化结果或调用点。

K90 当前配置排除 `fairplayd.H2`，历史真机报告的失败发生在 IOKit 服务查找阶段。Ace 6 已观测到成功打开客户端，仍需核对各自的退出条件。K90 最新一轮设置修复验证的是电池、存储和屏幕使用时间。NX789J 的公开记录验证了下述冷页写入修复，所查记录未给出同一原生任务早退的可比轨迹。[K90 历史记录](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/1cdd9218cedecc792df800f910fe6232630bcc00/docs/analysis/2026-11-08-issue-reassessment.md) · [K90 当前设置修复](https://github.com/iola1999/hackios-redmi-k90-annibale/commit/1cdd9218cedecc792df800f910fe6232630bcc00) · [NX789J P1-1](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/983e37628dbc24e7e64622d621de0b0daad4566b/docs/issue_tracker.md#L237)

## `allSecondaryCombined` 写入

K90 `b5r71` 的 APFS 写入和 VM fault 记录将 60 字节 `EFAULT` 定位到 `bcopy_phys_internal()`。当物理目标需使用每 CPU 拷贝窗口时，旧实现关闭抢占后调用 `copyin()`，冷用户页缺页进入 `vm_fault_internal()` 并返回 `KERN_FAILURE`。K90 `b5r73` 复测无同类异常，NX789J `trial-124` 复测通过冷 `mmap` 页写入，并观察到 `locationd` 跨过此前的崩溃时间窗。[K90 定因](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/5190326a92ec1122fa7c4e16f43ddcbc48648bc3/docs/progress/2026-11-28-batch23-results.md) · [K90 验收](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/5190326a92ec1122fa7c4e16f43ddcbc48648bc3/docs/progress/2026-11-28-batch24-results.md)

motion-24 的内核和链接清单摘要与实测载荷记录一致，清单包含旧版 `loose_ends.o`。Ace 6 的 `cluster_write()` 可通过物理 `uiomove()` 到达该函数，且源码存在同样的抢占问题。motion-24 在错误发生后读到覆盖 60 字节缓冲区的可读映射，实际写入时的缺页结果仍待采集。motion-23 的目标写入正常但定位查询仍卡住，因此写入异常与设置卡死须分别验收。

将 K90 与 NX789J 一致的修复直接纳入 `xnu26/files/osfmk/arm64/loose_ends.c`。只在用户缓冲区与每 CPU 拷贝窗口之间使用 256 字节栈中转，访问用户页的 `copyin()` 和 `copyout()` 在窗口关闭时执行，保留原错误返回和直映路径。常规构建替换缓存的旧对象。[物理拷贝修复来源](https://github.com/iola1999/hackios-xnu-kernel/commit/cd05547fefbb174bd60eb919476e5ac323576c52)

## 验证范围

- Clang 和 GCC 的 ASan/UBSan 测试均先复现旧实现的 60 字节用例失败，再通过修复后的七个用例，覆盖读写两个方向、跨页、错误传播及窗口释放、直映和物理页互拷。
- 常规 23G90 内核构建编译 94 个单元并完成链接。清单仅包含新版本的物理拷贝对象，并复用已验证的 PLQ110 `ath12k` 对象。System03 和原生服务配置沿用现有基线。
- 下次真机验收覆盖冷映射写入、原目标写入、`locationd` 生命周期，以及定位服务搜索入口。若出现早退，收集任务启动到退出的进程状态和初始化返回码，保持原生授权和回复行为。
