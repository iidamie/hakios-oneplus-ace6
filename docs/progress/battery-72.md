# battery-72 · UFCS 无界面客体

## 运行方式

23G90 的实验辅助卷新增一次性 `launchd` 后台任务。任务以 `mobile` 身份从 `/private/ramboot` 启动 ARM64 QEMU 解释器，直读 Boot RAM 卷上的最小 Linux 客体。固定配置为单 vCPU、256 MiB 客体内存、串口输出，无网络及硬件直通。无需安装 UTM SE、导入 `.utm` 或通过文件选择器打开客体。

运行器分离监督进程和 QEMU 工作进程，记录依赖加载、清理状态及进程退出码。客体未在 180 秒内结束时，监督进程回收工作进程并返回失败。首个 PLQ110 验证包使用本地已有 UTM SE v5.0.9-2 归档的原始 ARM64 解释器及依赖，按其 Mach-O 加载命令收集闭包。正常发布还需要从可复现的源码构建精简解释器，并测量常驻和单次会话开销。[UTM v5.0.9-2 的解释器构建配置](https://github.com/utmapp/UTM/blob/3d4b8d8cb1ce93a8b1a9610695c12487685f0c15/scripts/build_dependencies.sh#L1052-L1065) · [QEMU 10.0.12-utm 启动入口](https://github.com/utmapp/qemu/blob/6601422e1fff2da1376faafb1e4c2c5cdb2d8003/system/main.c)

## 验证

| 环境 | 结果 |
| --- | --- |
| WSL x86-64，QEMU 10.0.12-utm TCI 共享库 | Clang 和 GCC 构建的运行器均验证缺失库报错退出，以及客体缺失端点重试、原版 `ufcsd` 以状态 0 退出、Linux 关机和 QEMU 清理。以非 root 用户复测正常退出和超时回收，均通过。 |
| 23G90 本地 RAM 载荷 | 初版将 22 个框架放入辅助卷，XNUP 超过运行态 USB 的 60 MiB 边界。修订版由独立传输的 Boot RAM 卷承载解释器、框架和客体，辅助卷登记启动任务。两个 APFS 卷回读及 Windows XNUP 检查均通过。XNUP 为 38,797,736 字节。System03、Stage1、内核、Wi-Fi 和展开后的 1022 字节 cmdline 继续复用。 |
| 一加 Ace 6 PLQ110，iOS 26.6.2（23G90），`battery-72-r2` | Boot RAM 卷传输校验通过。23G90 启动并进入 `launchd` 早期任务，USB 双向各 65,536 字节通过回环校验。之后 USB 控制台采集超时，ADB 再次检测到 PLQ110，并确认 Android 完成开机。 |

最后一份控制台快照停在 `launchd` 的 `prng_seedctl` 早期任务。未采到无界面启动器、Mach-O 加载结果、客体串口标记或 QEMU 退出状态。载荷的 `loader_return_after=0` 已核对，现场没有捕获五指返回或其他退出原因，Android 的 `bootloader` 启动原因不足以区分触发来源。客体真机验收未通过，退出原因待查。

前一轮在 23G90 安装并打开了 UTM SE。文件选择器的「打开」与文件 App 复制均无有效结果，未观察到客体启动。其故障根因尚未确定。无界面客体直接从辅助卷启动，验证范围与原文件导入链路独立。

本轮夹具只使用客体内的退出命令。UFCS 继续运行于 5 V 探测配置。真正的认证接入需要在客体通过 23G90 验收后实现受管设备接口，并验证该附件和 GLINK 代次内的原厂会话结果。正式服务应依据实测冷启动耗时和原厂认证时限确定客体的启动与回收策略。[接口和验收条件](../analysis/battery-70.md)
