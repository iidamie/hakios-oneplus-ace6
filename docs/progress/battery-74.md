# battery-74 · UFCS Android ELF 指令执行

23G90 的一次性用户态测试进程装载同机 PLQ110 的原版 `ufcsd`、`linker64` 和 Bionic。宿主进程是 ARM64 Mach-O，文件、时间和等待操作通过 Darwin 接口完成。客体 AArch64 指令由 Unicorn TCI 解释执行，Linux `svc #0` 仅分派到本轮覆盖的文件、内存、信号状态、线程、TLS、futex、时钟和退出接口。线程调度限定为两个协作式客体线程，文件视图限定为只读白名单。[执行入口](../../tools/ufcs-runtime/linux-exec.c)

此前 Bionic 的带标签数据指针在客体取数时未按 EL0 TBI0 语义处理。编译时启用 Unicorn AArch64 数据地址补丁，运行时设置 TBI0 和 TBID0，保留客体 4 KiB 页权限与宿主不可执行内存。引擎固定到 `f31e417c7c38701f3ad5d45913016a8e17a5109b`。构建采用 `UNICORN_ARCH=aarch64`、`UNICORN_TCG_INTERPRETER=ON` 和 `-DACE6_LINUX_USER_TBI`。ARM64 iOS 版本链接静态引擎，仅动态依赖 `libSystem.B.dylib`。[Unicorn 源码与许可证](https://github.com/unicorn-engine/unicorn/tree/f31e417c7c38701f3ad5d45913016a8e17a5109b) · [引擎构建补丁](../../tools/ufcs-runtime/unicorn-linux-user-tbi.patch)

即时完成的系统调用在解释循环内返回，进入等待或退出时才交回调度循环。解释缓存上限为 8 MiB，客体映射按需提交宿主页。WSL 使用同一套原厂文件运行五次 `exit`，耗时中位数从 1.52 s 降到 0.87 s，CPU 时间中位数从 1.57 s 降到 0.95 s，峰值 RSS 从 217 MiB 降到 28 MiB。这些是宿主一次性退出流程的数据。

| 环境 | 结果 |
| --- | --- |
| WSL，Clang 和 GCC ASan/UBSan | 以非特权用户在隔离网络命名空间运行 `qualify`。原版 `ufcsd` 在端点缺失时完成重试，读取一次 136 字节的退出测试消息后以状态 0 退出。两种编译器均通过。 |
| ARM64 iOS 交叉构建和载荷回读 | Mach-O 构建、APFS 回读与 XNUP 对照通过。只替换辅助卷，复用 System03、Boot、Stage1、内核和 Wi-Fi，实际 cmdline 展开为 1022 字节。 |
| Ace 6 PLQ110，23G90 | 完成一次 RAM 启动。辅助卷已挂载，系统到达 `launchd` 早期引导，USB 双向各 65,536 字节校验通过。随后设备回到 Android 并完成启动。采集未看到测试任务的启动、重试或正常退出标记，也未捕获返回触发事件。 |

本地载荷将测试进程配置为 `launchd` 一次性 `mobile` 任务。测试端点只提供退出消息。现有真机日志只能确认任务文件已随辅助卷加载，`ufcsd` 的启动退出验收仍待完成。真实设备端点和 UFCS 高功率充电也仍待后续验收，同机提取的二进制和载荷保存在本地。[运行方案](../analysis/battery-70.md#按需运行的候选方案)

后续复现定位到 `launchd` 对测试程序签名的拒绝，改用项目既有的链接器签名后，原版 `ufcsd` 在 23G90 完成启动和正常退出。[修复与验证](battery-75.md)
