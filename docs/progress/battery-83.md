# battery-83 · UFCS 探测电压读回

[battery-82](battery-82.md) 在 PLQ110 上读回了当前会话的真实 ADSP 认证判决和三项适配器能力。随后两条 `SOURCE_INFO` GET 都返回零，探测把适配器运行时遥测当成了启动阶段的实测 VBUS。

同机安装模块确认 `SOURCE_INFO` 的 USB GET 属性为 `0x3e` 和 `0x3f`。原厂在首次 PDO 请求后，从监控和电流调节路径查询这组属性。SC8517 的 `CP_GET_VIN` 则读取有线充电主题，主题经 buck HAL 获取独立的 USB `VOLTAGE_NOW`。原厂日志中的初始请求为 5000 mV／800 mA，启动跟踪随后读到 4984 mV 的 VIN。[原厂 UFCS 启动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c#L3099-L3152) · [原厂 buck 实测电压](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8577-L8600) · [原厂启动取证](../analysis/battery-67.md)

模式 11 和 12 在读完能力后，使用当前附件和 GLINK 通道的 PMIC USB 电压读回确认 4.3–5.5 V。采样期间若出现输入或角色刷新，作废该次电压应答，重新确认输入角色，再在原有时限内重读。异常、缺失或跨会话的结果仍走受保护的清理流程。确认 ADSP 和 SC8517 空闲并完成退出电压读回后，才将输入交回普通充电。探测使用原有的 5 V 配置，适配器 `SOURCE_INFO` 继续保留为运行时协议字段。

## 验证

- Clang 和 GCC ASan/UBSan 回归通过。覆盖因输入刷新而重读电压、零值及越界 VBUS 的拒绝，以及既有充电、温控、SN28、IOKit 和 UFS 回归。
- 23G90 内核完整构建 105/105，Windows 和 WSL XNUP 回读及 Wi-Fi 接收器绑定通过。载荷仅替换内核，复用 System03、Boot、Stage1、Wi-Fi、辅助 APFS 和 1022/1023 字节展开启动参数。

## 真机结果

- PLQ110 换接原装充电器后，ADSP 当前会话认证通过。线材、厂商功率表和两档 PDO 均可读取。PMIC 实测 VBUS 为 4955 mV，ADSP MOS 保持关闭。电池座、USB 座和充电 MOS 温感分别为 38.9、39.5 和 37.8 °C，均通过本轮探测检查。
- 确认 SC8517 输出关断和 ADSP 退出后，恢复 5 V DCP，输入限流读回 2 A。Wi-Fi 留存 3,124 条连续记录。换接前及接回电脑后，USB 均通过双向各 65,536 字节校验。退出日志记录了五指手势，Android 完成启动，SN28Z729 重新绑定。
- 采样时 `power_ready=0`。同机原厂成功记录中，首次 `0x70` 在 PDO 就绪 `0x74` 约 192.8 ms 后到达，随后才发 5000 mV／800 mA 请求。本轮只做能力探测，没有进入等待初始 PDO SET 的阶段。这个观测无法判定 `0x70` 是否缺失。[原厂 PDO SET 等待](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L14054-L14099)

## 高功率依赖取证

此前已确认 `horae_shell_temp.ko` 从用户态接收外壳温度，由充电公共层读取 `shell_back`。本轮在同机原厂 Android 上通过独立 tracefs 实例观察 `proc_shell_write`，记录到四次调用，均来自 `/system_ext/bin/horae` 的 `st-fitting` 线程。跟踪完成后移除了本轮实例与探针。该线程的传感器输入和估算系数仍待确认。高功率执行还需完整充电曲线、运行时 PDO 保护和 SC8517 持续看门狗证据。[已有温度接口分析](../analysis/battery-64.md) · [原厂外壳温度选择](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L6163-L6230)
