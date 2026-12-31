# PLQ110 UFCS 运行时保护与 SC8517 关断

## 原厂保护的两个计数

同机 `oplus_chg_v2.ko` 的 `oplus_ufcs_monitor_work` 在 `0x67748–0x67760` 用原厂时钟的整秒字段限制温度检查。`0x67894–0x678cc` 使用 80 °C 阈值，连续第 10 组超限时开始报告 BTB 异常。`0x67964–0x679a0` 对连续异常计满 8 次后投 UFCS 停机票。第 10 组同时是第一张异常票，因此最早在连续第 17 次检查触发停机。`0x679d8–0x679e4` 给普通有线充电投 1000 mA ICL 上限。正常读数会清除尚未锁存的计数。[原厂温度检查与投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c#L4157-L4180)

Ace 6 电池 worker 用实际 ADC5 的电池座、USB 座及充电 MOS 样本推进这两个计数。每次计数既要跨到下一整秒，也要有不同的有效转换组。ADC 新鲜度仍独立检查。触发后退出当前 UFCS 会话，限制同一附件的普通充电 ICL，确认拔线后清除限制。1 A 是上限，DCP 的 AICL 原厂阶梯可以选出更低的有效值。USB 连接器独立的温控、放电保护和恢复路径继续生效。

## SC8517 停止和交接

- 仅有持有物理泵所有权的 worker 能经 SE8 发出关断写入。先停 MOS 并读回，再关闭和读回 watchdog。已存在或归属未知的固件会话只做只读检查。
- 关断不依赖 GLINK 槽空闲。存在热保护、通道掉线、附件变更或 quiesce 请求时，可先关本地泵再完成 ADSP、VBUS 和 DP/DM 交接。当读回无法确认关断时保留所有权，运行时按 500 ms 间隔重试。GLINK 整体退出可跳过 quiesce，worker 停止入口仍有一次最后的硬件关断尝试。所有权未释放时拒绝正常热交接。
- 模式 11 没有取得物理泵所有权的启动路径。关泵、失败重试和冲突模拟由宿主夹具覆盖。5 V 实机探测可核对温感、MOS 只读状态、会话退出和交接。

## 23G90 认证接入条件

重新检查了同机 `ufcsd` 的 ELF 程序头及动态依赖。该程序由 `/system/bin/linker64` 加载，并依赖 Bionic、`libcutils`、`liblog`、`libbase`、`libutils` 和 Android `libc++`。其材料提供例程在进程内部，已有取证未发现独立的认证 RPC。23G90 目前缺少原厂支持的可移植提供方或能原样运行该进程的兼容环境，也就无法形成设备当前附件和传输会话的真实 ADSP 认证判决。[原厂服务接口](battery-63.md#原厂服务接口) · [会话判决边界](battery-64.md#认证提供方与固件判决)

高功率运行还依赖有效的外壳温度、完整曲线、运行时 PDO 调节和 SC8517 物理看门狗的持续工作证据。模式 11 继续执行 5 V 探测与交接。[动态 PDO 事务](battery-68.md) · [物理看门狗取证](battery-67.md#物理看门狗)
