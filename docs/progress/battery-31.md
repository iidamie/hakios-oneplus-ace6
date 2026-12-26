# battery-31 · PLQ110 SDP 策略与保护输入验证

在 [PMIC SET 传输](battery-30.md) 上实现 SDP 限流、FCC/FV 选择和初始写入计划。显式验证模式 `--battery-sdp-qualify`（`ace6_battmgr=6`）接入真实 USB 与 SN28 遥测。实际 SET 留待原厂保护链路接齐。

## 原厂对照

- 原厂使用 `input-power-mw` 计算输入限流。PLQ110 的 SDP 档为 2500 mW，按 5 V 计算为 500 mA，实际输入还受端口电流上限约束。FCC 取对应温区及电压档位的有线表。[有线投票与端口上限](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L770-L839)
- PLQ110 运行设备树的充电规格版本为 2。原厂模块 `oplus_comm_get_temp_region_max` 的此版本分支使用九列。正常温区的 SDP FCC 为 600 mA，基础 FV 为每电芯 4530 mV。有效 FV 应扣除原厂当前降压投票，既有 Android 现场分别观察到 4490 和 4530 mV。资格模式只报告基础 FV，等待真实降压值。[FV 与电压档位](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L1139-L1218)
- 连接的 PLQ110 在 Android 只读回查报告 SDP、4.881 V、491 mA、端口上限和实际 ICL 均为 500 mA，电池报告充电，电量计温度 27.9 °C。实机模块的非 SOCCP 路径用 `0x32/0x47` 读取 `USB_GET_POWER_ROLE`，值 1 进入反向充电逻辑。上述 SDP 连接报告角色值 0，同时 `otg_online=1`。角色值 0 仅表明固件未报告反向充电，仍需独立确认 Type-C 受电状态。[原厂 HAL 角色读取](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L8767-L8799)
- 设备启用 USB 温度保护 V2。原厂 PMK8550 ADC5 的左右入口为 `0x74a` 和 `0x75e`，分别带 Gen4 通道标记。一次 IIO 采样为 912716 和 911029，两路是独立读数。过热流程涉及输入挂起和 PM8550VS 的放电 GPIO。移植需按此路径实现双路采样、过热处理及恢复，通用 USB `temp` 字段无法提供这两路数据。[双 NTC 输入和换算](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_mms_wired.c#L1982-L2054) · [原厂过热反应](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_mms_wired.c#L2701-L2755)

## 实现与验收范围

- 资格模式仅在同轮首尾都确认 USB 输入，且适配器类型为 SDP 时计算候选值。ICL 取端口上限与 500 mA 中较低者。低于 PLQ110 4.3 V 欠压阈值或超出非 PD 5 V 供电窗口时停止生成计划。该窗口的上限使用 USB Type‑C Figure 4-38 的 5.5 V。[USB Type‑C 规范](https://www.usb.org/sites/default/files/USB%20Type-C%20Spec%20R2.0%20-%20August%202019_0.pdf#page=226)
- GENI 样本仅在电芯、SOC、温度读取和资源恢复成功后提交。失败立即撤销，达到 6 秒视为过期。FCC 在最高电芯电压达到 3980 mV 时升档，同一温区按设备树的 180、300 或 400 mV 迟滞降档。资格模式用 SN28 温度选区，正式接入仍需原厂外壳温度、温区切换迟滞和其他投票。
- 宿主验证的首次接管计划先请求关闭输出，再设 ICL、FV 和 FCC，最后才允许使能输出。执行方需逐笔确认写入并复核当次连接的保护状态。这个顺序将已知限值设定在输出使能前，适用于 HakiOS 首次接管时输出尚未配置的情况。连接器保护、真实 5 V 受电角色、可信电池或动态投票缺失，以及反向供电、CHGR 无有效状态、充满、达到目标 FV 或温区停充，均拒绝计划。
- Clang 和 GCC 的 ASan/UBSan 宿主回归覆盖端口限值、FCC/FV、分片 SET/GET、拒绝写入、角色回复失败、适配器变化、数据失效和拔插。IOKit、SMC 与现有启动参数回归通过。23G90 内核完成 101 个单元编译与链接。同一启动基线将 `ace6_battmgr=5` 替换成 `6` 后仍为展开后 1021 字节。
- 本轮只有 Android 只读回查。设备仍在 Android，未启动 Darwin、生成新 XNUP 或写入充电配置。下一阶段需接入双 NTC、输入挂起、放电和恢复，再验证动态投票、部分写入失败、断链、休眠及退出交接。
