# PLQ110 原厂 ufcsd 的 23G90 运行条件

## 现有用户态

与当前 PLQ110 启动配置对应的 XNU 源树中，`bsd/kern/kern_exec.c` 的 `execsw` 只注册 Mach-O、通用二进制和解释器脚本。仓库现有用户态也没有 Android ELF 加载器或 Linux 系统调用层。原厂 AArch64 ELF 无法通过现有的 `execve`、`posix_spawn` 或 `launchd` 直接启动。即便配齐 Android 动态库，仍需要 Linux 系统调用语义。[XNU exec 实现](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/kern_exec.c)

## 同机依赖与隔离回放

在已启动的 PLQ110 原厂 Android 上，调用原厂 `linker64 --list` 解析实际载入路径。`/system/bin/linker64` 是 Android Runtime APEX 中加载器的符号链接。运行时同时解析到 `/system/lib64/libc++.so` 和 `/vendor/lib64/libc++.so`，并经 APEX 和 system 路径载入 Bionic、`libdl_android` 和 `libvndksupport`。隔离环境沿用真机生成的 linker namespace 配置和符号链接。16 个只读取证文件逐一通过设备与宿主 SHA-256 核对，`ufcsd` 与 battery-61 的取证副本一致。[Android linker namespace 文档](https://source.android.com/docs/core/architecture/vndk/linker-namespace)

| 路径 | 宿主验证 |
| --- | --- |
| WSL Linux 用户态，QEMU user-mode | 原厂加载器解析出的库路径与真机一致。未经修改的 `ufcsd` 以非 root 身份启动。设备端点缺失时重复收到 `ENOENT`。在仅供测试的 FIFO 上打开端点、读取 136 字节的原厂退出命令，并以状态 0 退出。 |
| QEMU 全系统，ARM64 Linux 6.12.115 `virt` | 无网络和硬件直通的客体中，原版 `ufcsd` 以 UID 1000 执行。缺失端点重试和退出命令均通过，客体正常关机。这条执行路径使用客体自己的 Linux 内核。 |
| 23G90 上的独立 Linux 客体 | UTM SE 提供无需 JIT 的 ARM64 全系统解释器。已按公开的 UTM QEMU 配置格式打包退出夹具并校验归档回读，待在 PLQ110 验证导入、客体启动、状态可见性和进程生命周期。 [UTM SE 与 iOS 支持](https://docs.getutm.app/installation/ios/) · [UTM 虚拟机配置](https://github.com/utmapp/UTM/blob/v5.0.9-2/Documentation/Architecture.md) |

FIFO 夹具只传原厂退出命令，用于确认执行环境和进程退出。它未发送认证材料请求，未模拟认证成功，也不提供 Linux `ioctl` 或充电硬件访问。QEMU user-mode 的结果仅覆盖 Linux 宿主的用户态转换。23G90 的候选采用全系统客体，避免在 XNU 内引入通用 Linux 系统调用层。[QEMU 系统与用户态模拟说明](https://www.qemu.org/docs/master/about/index.html)

## 接入与真机验收边界

生产接入需要在受控客体中保留原厂 `/dev/ufcs_dev` 的阻塞读取、`ioctl` 和进程退出语义。23G90 端限制为单一受管提供进程，保持 ADSP 控制和物理泵所有权在现有电池 worker，核对附件及传输代次。桥接未连接、进程退出、拔线或 GLINK 换代时撤销该会话的可用状态。验收需在同一次 23G90 运行中取得实际连接的适配器、原厂提供方与 ADSP 的真实会话判决，并核对退出后的保护交接。当前候选包只验证客体启动和退出，仍缺生产桥接。 [原厂服务接口](battery-63.md#原厂服务接口) · [动态保护和关断](battery-69.md)
