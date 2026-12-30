# PLQ110 原厂 UFCS 协商链路

## 同机证据

从原厂 Android 提取 `ufcs_class.ko`，核对设备与宿主 SHA-256 一致。复用已核对摘要的 `oplus_chg_v2.ko` 和同机设备树。使用 RzGhidra 反编译及 AArch64 指令和重定位记录交叉核对。本地材料保存在 `device-info/battery-59-stock/`。

设备树为 PLQ110 指定 ADSP UFCS、ADSP DP/DM 和虚拟充电泵。虚拟充电泵的主设备是 SC8517，挂在 QUP GENI `0x9a0000` 上，I²C 地址 `0x69`，控制中断使用 GPIO163。另一子设备为 ADSP MOS。实际安装的 `sc8517_cp_set_work_mode()` 进入 SC8517 硬件配置，`sc8517_cp_set_work_start()` 读写芯片并设置充电使能。ADSP 的 UFCS 协议 watchdog 入口在该版本仅返回，原厂充电策略另有充电泵 watchdog 调用与过程监控。[OnePlus 原厂 UFCS 策略](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c) · [SC8517 驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c)

## AP 与 ADSP 接口

原厂 Android 的 `6-0069` 绑定 `sc8517-master`，父总线为 `9a0000.i2c`。同地址的 `11-0069` 属于 PMIC GLINK debug 虚拟总线。主泵使用 I²C Hub 0 SE8，GPIO206 为 SDA，GPIO207 为 SCL，原厂总线配置为 400 kHz。23G90 现有 SN28Z729 GENI 路径使用另一个 SE。

| 原厂入口 | PLQ110 非 SOCCP 接口 | 用途 |
| --- | --- | --- |
| `oplus_chg_adsp_dpdm_switch_set_switch_mode()` | USB SET `0x33`，属性 `0x10`，值 0 | UFCS 入场和回到 AP 均关闭 VOOC PHY |
| `oplus_chg_adsp_ufcs_handshake()` | USB SET `0x33`，属性 `0x36`，值 1 | SET ACK 后等待独立通知 `0x71`，原厂检查 12 次，每次 10 ms |
| `oplus_chg_adsp_ufcs_get_dev_info()` | USB GET `0x32`，属性 `0x3a/0x3b` | 读取设备信息低、高 32 位 |
| `oplus_chg_adsp_ufcs_get_pdo_info_buffer()` | 通知 `0x74`，随后 GLINK `0x10005`，消息 ID 0 | 请求 20 字节，回复布局 152 字节，有效数据最多 128 字节 |
| `oplus_chg_adsp_ufcs_exit_ufcs_mode()` | USB SET `0x33`，属性 `0x3d`，值 1。电池 GET `0x30`，属性 `0x38` | 安装版本按设备树启用运行状态确认，最多 30 次，每次间隔 20 ms |

回复的 64 位数据区从偏移 16 开始，长度与 ID 分别在偏移 144、148。最多七个有效 PDO。用同机 `ufcs_pdo_select()` 交叉核对电压和电流字段的位置及 10 mV／10 mA 单位，步长定义来自原厂头文件。HakiOS 使用现有 PMIC GLINK 回复槽和分片校验。
[原厂 UFCS 数据格式](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/ufcs/include/internal/ufcs_msg.h)

适配器实时信息使用 USB GET 0x32 的属性 0x3e／0x3f。两次读取按原厂 HAL 顺序执行。低字包含 VBUS 和 IBUS，各以 10 mV 和 10 mA 为单位。高字包含适配器 USB 口温度和内部温度，零字段表示缺测。能力探测在读取 PDO 后记录这组值，再退出 UFCS。记录的电压、电流来自适配器，与 PMIC 本地读数分别保留。[OnePlus ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L14182-L14221)

## PLQ110 高功率路径

同机模块的 SC8517 模式查询和支持检查均指向 BYPASS。原厂按双电芯及 11 V 目标电压选出 1:1 路径，启动阶段先根据最高电芯电压计算 VBUS 窗口，再启动 SC8517，并独立读取工作状态。SC8517 的 set_iin 直接返回，get_vin 从有线电源主题取得电压。输入阻抗策略在已进入 UFCS 充电后使用适配器实测电压、电流及电芯电压，动态限制源端电流。板级配置还包含 ADSP MOS 子设备及保护投票，需保持两个器件的所有权和退出顺序。[OnePlus 原厂 UFCS 策略](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c)

## 功率与验收边界

原厂设备树给出目标 11,000 mV 和 10,950 mA。上轮原厂运行记录宣告 120 W，实测最高 VBUS 5246 mV，随后受 96% SOC 投票限制退出。原厂门限为一加适配器最高 90%，第三方适配器最高 85%，温区及暖区门限另行评估。[上轮原厂对照](battery-58.md#原厂运行时对照)

模式 11 验证原厂 ADSP 识别和退出。它在确认的普通 DCP 附件上，以现有保护和初始 500 mA buck 限值开始。探测期间独占 PMIC 请求槽，拔插或保护变更后排空已发请求。只有固件运行状态退回 0 后才结束已建立的会话。现有 SDP/DCP 充电策略负责其余状态。

高功率验收还依赖可用的原厂认证服务和真实认证结果、线材能力、SC8517 硬件资源与读回、温度和阻抗保护、原厂功率曲线以及有线协议仲裁。应在这些路径完整后，用 Wi-Fi 遥测分别记录适配器能力、VBUS、IBUS、电池电流及保护退出。

## 原厂线材、功率能力和 MOS 状态

同机安装版本的 `oplus_chg_adsp_ufcs_get_emark_info()` 和 `oplus_chg_adsp_ufcs_get_power_info_ext()` 使用同一个 20 字节缓冲请求，分别使用 ID 2 和 ID 1。通知分别为 `0x76` 和 `0x77`。原厂最多检查 e-marker 60 次、扩展功率 20 次，间隔均为 10 ms。e-marker 只消费首个 64 位字，包含线材类别、硬件版本及以 10 mV／10 mA 编码的电压电流上限。扩展功率表可区分 UFCS、PPS 和 SVOOC，需结合 PDO 以及线材限值解释。

`0x75` 是认证就绪通知。原厂由独立的 `/dev/ufcs_dev` 调用链提供认证材料，随后发起独立的认证请求，并以固件回复判定通过。23G90 目前没有接入能提供原厂认证结果的服务。SN28 的电池包认证、适配器身份字段、e-marker 和认证就绪各自有独立语义。

PLQ110 同机提取的 `/odm/bin/hw/ufcsd` 经设备与宿主 SHA-256 对照。ELF 的解释器为 `/system/bin/linker64`，动态依赖包括 `libcutils.so`、`liblog.so`、`libbase.so`、`libutils.so` 和 Bionic。将此可执行文件放入辅助卷无法在 23G90 启动原厂服务。高功率入口需要可在目标系统运行的原厂认证提供方，以及属于当前附件会话的固件验证结果。

同机 init 配置以 `system` 身份启动 oneshot 服务，并将 `/dev/ufcs_dev` 交给 `system:system`。AArch64 指令确认服务工作线程打开该设备，调用 `read` 和 `ioctl` 后关闭。23G90 缺少运行这一原厂 ELF 的 Android 加载环境和相应字符设备服务。接入后的会话需将认证回复关联到本次附件，并在拔插、固件退出或传输丢失时作废。

同机 `oplus_chg_adsp_cp_get_work_status()` 的非 SOCCP 分支使用 USB GET `0x32`、属性 `0x27` 读取 ADSP MOS。物理 SC8517 另经 GENI SE8 访问，安装模块的 `sc8517_cp_get_work_status()` 在 I²C 地址 `0x69` 读取寄存器 `0x02` 的 bit 0。原厂启动 SC8517 时设置 1000 ms watchdog。SE8 和 SN28 所在的 SE1 共享 I²C hub 的核心时钟和互连。接入 SC8517 前需处理共享资源的持有与恢复，并保留故障中断、watchdog 和关断读回。

同机指令与原厂源码确认 SC8517 的 `set_work_start` 在禁用态执行 MOS 启动序列，再开启物理 watchdog。关断分支解除 MOS 使能并关闭物理 watchdog。虚拟充电泵分派 watchdog 操作，ADSP 子设备的 reset 回调在 MOS 开启时重新下发工作启动。物理 SC8517 的函数表没有对应 reset 回调。后续启停接入需按各子设备实现分别验证工作状态、故障路径和资源交接。[SC8517 驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c) · [OnePlus ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

原厂的 11 V／10.95 A 是板级能力上限。PLQ110 设备树选择 `pps_ufcs_curve_v2`，按 SOC、温区和电芯电压切换曲线，并独立进行温度和阻抗限流。验收应按时间关联能力、请求、实测 VBUS／IBUS、电池电流及活跃保护投票。静态能力与每次测得的源端功率分别记录。[原厂 UFCS 策略](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c)

本机曲线选择读取 `COMM_ITEM_UI_SOC`、`COMM_ITEM_SHELL_TEMP` 和 `GAUGE_ITEM_VOL_MAX`。曲线每档包含目标 VBUS、单电芯电压上限、目标 IBUS、标志及停留时间。原厂用持续超阈值或档位时限推进曲线，另外对温控、阻抗、抑制与电池保护计算最小有效电流投票。外壳温度与 SN28 电池温度各有独立来源。原厂阻抗表在平均值达到 125、130 和 190 mΩ 时依次降到 10、8 和 5 A，达到 480 mΩ 时停止。宿主回放只验证曲线和阈值选择，未包含真实电流控制、温度状态机及充电泵运行保护。[原厂曲线](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/strategy/oplus_strategy_pps_ufcs_curve_v2.c) · [原厂阻抗投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_impedance_check.c)
