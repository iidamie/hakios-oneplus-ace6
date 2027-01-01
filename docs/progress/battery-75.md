# battery-75 · UFCS 启动任务的签名故障

`battery-74` 的最后一份运行态 USB 日志停在 `usermanagerd` 等早期 `launchd` 任务，同机原厂 Android 的 PMIC PON 记录表明设备经 `PS_HOLD` 硬复位。`battery-75` 增加对 XNU、启动加载器和 Android 传输状态的监测，捕获 `launchd` 尝试执行 `org.hakios.ace6.ufcs-elf-qualification` 后的 `unexpected exec of non-platform binary` panic。拒绝发生在本地测试程序的 `main()` 之前，原版 `ufcsd` 没有进入执行。

实际辅助卷回读显示，`battery-74` 的 ELF 宿主程序与 `battery-75` 新加的监督器都经过了后置签名，两个 Mach-O 的 CodeDirectory flags 都为 `0x0`。23G90 的 HakiOS 平台代码判定要求该载荷内的可执行文件具有 `CS_ADHOC`，已验证的遥测程序使用 Darwin 链接器生成的 `0x20002`。修订版本按同一构建方式链接两个测试程序，并在打包前和 APFS 回读时验证签名标志。测试任务继续以 `mobile` 运行，系统沿用原有签名检查。[HakiOS 的平台判定](../../hackios-xnu-kernel/xnu26/files/bsd/kern/kern_minimac.c) · [签名构建检查](../../tools/ufcs-runtime/check-signature.py)

监督器记录入口、子进程创建、执行失败的 `errno`、子进程退出码及信号。构建时给两个 Mach-O 使用 `-Wl,-adhoc_codesign`，然后用 `python3 tools/ufcs-runtime/check-signature.py` 检查实际入包的可执行文件。验证使用同机未修改的原版 `ufcsd`，测试端点仅提供退出消息。[原生监督器](../../tools/ufcs-runtime/launch-check.c)

| 环境 | 结果 |
| --- | --- |
| WSL，Clang 和 GCC ASan/UBSan | 以非特权用户运行原版 `ufcsd`，验证缺端点重试和正常退出。监督器另覆盖待执行文件缺失、子进程非零退出和信号终止。 |
| ARM64 iOS 交叉构建与回读 | 签名检查拒绝复现载荷的两个旧程序，接受修订载荷的两个链接器签名。APFS 回读和 Windows XNUP 校验通过。复用 System03、Boot、Stage1、内核、Wi-Fi 和展开后的 1022 字节 cmdline。 |
| Ace 6 PLQ110，23G90 | `battery-75` 复现并捕获启动 panic。`battery-75-r2` 中 PID 1 以 UID 501 启动监督器，原版 `ufcsd` 完成缺端点重试和退出测试，ELF 宿主和监督器均报告退出状态 0。USB 双向各 65,536 字节校验通过。记录到五指返回标记，ADB 确认恢复原厂 Android 并完成启动。 |

修订载荷从主机首次捕获 ELF 宿主开始标记到首次捕获子进程退出约 71 秒。该间隔来自整机冷启动期间的 USB 控制台采集，尚未拆分为解释器初始化、原厂程序执行及调度等待时间。真实充电会话的启动时延仍待测量。
