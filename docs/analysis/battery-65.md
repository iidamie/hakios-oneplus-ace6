# PLQ110 UFCS 充电泵职责与外壳温度降额

## 原厂充电泵职责

同机设备树的 `oplus,ufcs_virtual_cp` 并联配置以 SC8517 为主泵，主泵上限为 10950 mA，第二子设备 ADSP MOS 的输入电流预算为零。该子设备通过 `oplus,ic_func_group` 绑定 `mos_groups`。安装模块的 `__oplus_chg_ic_register()` 读取这张表，`oplus_chg_adsp_cp_get_func()` 查询支持后才分发。设备树列出的 `0x13b` 解析为 `CP_GET_TEMP`。`CP_SET_WORK_START`、`CP_GET_WORK_STATUS` 和 `CP_WATCHDOG_RESET` 分别为 `0x137`、`0x138` 和 `0x13e`，均未列入该板的功能组。通用 HAL 里的 ADSP 重发逻辑因此不能作为 PLQ110 的续期实现。[原厂 ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

PLQ110 的 SC8517 在 BYPASS 设置和启动时写入 1000 ms 看门狗配置。在安装模块的物理泵分发表中未找到独立续期回调。Android 接电脑时的只读采样确认 MOS 控制寄存器为 `0x78`，看门狗寄存器为 `0x06`。宿主启停例程增加看门狗配置读回，停止后无法确认时继续保留资源所有权。物理看门狗在真机连续充电中的服务机制仍需查证。板级 MOS 温度来自 `svooc_mos_btb_therm`，和连接器温感、外壳温度各自独立。[SC8517 原厂驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c)

后续同机 Android UFCS 采集已核对到约 93 秒的 SC8517 工作读回及拔线关断。采样时第三方模块状态未确认。[物理看门狗取证](battery-67.md#物理看门狗)

## 动态温度投票

用安装模块的 `cgcl_strategy_init()` 和 `cgcl_strategy_get_data()` 对照 PLQ110 设备树。进入时选择首个覆盖当前温度的档位。升温严格越过上限后降低电流，降温到达回升点后按原厂索引逐档恢复。同一温度保持已选档位。电流档依次为 11000、9100、7500、6000、5000、4000 和 3000 mA，仍需叠加电池曲线、阻抗、线材、PDO 和板级电流上限。宿主回归覆盖升降温边界、跨档和会话重置。23G90 的外壳温度发布、MOS 温感及高功率执行仍待接通。[原厂外壳温度发布](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c)

## 会话与充电交接

旧代码在关断时仅核对 GLINK 通道，USB 拔插后可能对同一通道上的新附件发送旧会话的 EXIT。修复把请求和读回均绑定到 USB 附件及 GLINK 代次。普通充电恢复前，固件空闲、两路 MOS 关闭、输入存在位与安全 VBUS 必须属于同一次资格检查。换线或重连时重查完整链路。[认证边界](battery-64.md#认证提供方与固件判决)
