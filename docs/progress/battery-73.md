# battery-73 · UFCS Android ELF 装载

实现按需用户态兼容层的 ELF 装载和 AArch64 进程启动数据。加载原版 `ufcsd` 与 Android `linker64` 的 `PT_LOAD`，验证程序头和解释器路径，按 4 KiB 客体页检查映射、权限和重叠，复制文件内容并清零 BSS。启动栈包含 `argv` 和 Linux ELF 辅助向量，首个客体 PC 指向重定位后的 `linker64` 入口。[ELF 装载](../../tools/ufcs-runtime/elf-image.c) · [启动栈](../../tools/ufcs-runtime/elf-start.c)

同机 `linker64` 的可执行段末页和可写段首页位于同一个 16 KiB 宿主页范围。加载器将宿主内存用作客体数据，在客体 4 KiB 地址空间独立检查取指和写入权限。

| 环境 | 验证范围 |
| --- | --- |
| WSL，Clang 和 GCC ASan/UBSan | 使用同机 `ufcsd` 和 `linker64` 验证各自四个 `PT_LOAD` 段、BSS、辅助向量、入口地址及权限。回归覆盖截断、非法段权限和偏移、不可执行的入口、跨权限边界和重叠栈。 |
| arm64-apple-ios26.2 交叉构建 | 生成 ARM64 Mach-O 测试程序。 |

此轮验证止于解释器入口的客体布局。23G90 仍需接入指令执行、对应的 Linux 系统调用、Android 只读库视图，并用原版 `ufcsd` 完成缺端点重试和退出验证。该测试程序未打入系统载荷。正式充电配置和真实会话状态沿用原有路径。[按需运行设计](../analysis/battery-70.md#按需运行的候选方案)
