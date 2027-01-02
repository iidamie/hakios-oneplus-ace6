# PLQ110 原厂 UFCS 带载事务

在 PLQ110 的 Android 上，单独恢复 A 槽原厂 `vendor_dlkm` 后确认原厂 `oplus_chg_v2` 已加载，`fopbatt` 已停用，`/proc/opbatt` 已消失。保留当前 `vendor_boot`。用原装充电器从电脑 SDP 换接一次，随后换回电脑。设备端采集保留 2091／2091 条 tracefs 记录，未发现覆盖、丢弃或总线短传输。SMBus 原始事务和下层 I²C 记录描述同一组传输。

| 事件 | 起机时间 | SC8517 事务 |
| --- | ---: | --- |
| 配置 BYPASS | 133.255 s | `0x04 = 0x36`、`0x2c = 0xd1` |
| 挂起后进入 AUTO | 133.256 s | `0x15` 低两位从 `00` 改为 `11` |
| 开启 MOS | 134.303 s | `0x02 = 0x7a` 后写 `0x7b`，在 134.308 s 写 `0x04 = 0x36` |
| 持续工作 | 134.819–238.993 s | 252 次 `0x02 = 0x7b` 读回，相邻最大间隔 601 ms。期间只有状态读取。 |
| 拔线并关断 | 238.993 s | `0x02 = 0x7a` 后写 `0x78`，随后 `0x04 = 0x06` |
| 解除 AUTO | 239.013 s | `0x15` 低两位恢复为 `00`，换回电脑后恢复 SDP。 |

带载时日志反复记录 UFCS 看门狗派发请求物理泵的函数 318，驱动返回不支持。首次启动写入 `0x36` 后直到关断，全量总线记录没有续期写入或其他寄存器写入。证据确认了原厂软件路径的行为，芯片内部看门狗机制仍待确认。移植继续保留看门狗启停和读回。[原厂分发表](battery-93.md)

OnePlus 的有线充电回调在输入挂起后投票启用 `VOOC_CHG_AUTO_MODE`，在恢复输入前撤回投票。反汇编确认该回调经 VOOC PHY 调用 SC8517 的 `set_chg_auto_mode`，只修改 `0x15` 的低两位。目标设备日志对应了这两次切换。该模式属于输入挂起和恢复链路，HakiOS 的 UFCS 专属所有权实现将恢复固定模式纳入交还普通充电前的读回条件。[OnePlus 有线充电驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c) · [OnePlus SC8517 驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c)

89 个样本同时报告 `protocol=6` 和 `fast=6`。这段时间内 SOC 从 49% 升到 54%，独立 VBUS 为 7.593–9.189 V，量计温度为 23.0–24.7 °C，`shell_back` 为 26.356–27.601 °C。系统 USB `current_now` 在 BYPASS 时仅为 0–12 mA。该读数对应普通输入路径，后续功率测量需使用 UFCS 源端电压与电流的同次样本。该温区的原厂公共层选择量计温度，热区拟合输入的策略切换仍待验证。[温度选择规则](../progress/battery-92.md)
