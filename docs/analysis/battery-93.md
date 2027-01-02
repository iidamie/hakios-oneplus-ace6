# PLQ110 原厂充电驱动来源与 SC8517 看门狗

## 设备驱动来源

`fopbatt` 安装脚本替换 `vendor_dlkm` 中的充电内核模块，再重新打包并写回动态分区。只读检查确认，当前设备的 `oplus_chg_v2.ko` 与安装清单中的摘要一致，`/proc/opbatt` 也存在。KernelSU 的模块开关管理启动脚本，替换后的内核文件仍位于分区中。此前提取的两份同机模块都来自这份替换版本。

从安装前保存的本地 `super` 备份按逻辑分区元数据提取了 `vendor_dlkm_a`，并离线读取其中的 `oplus_chg_v2.ko`。该副本没有 `opbatt` 符号，可用作原厂静态对照。备份分区与当前设备的 `vendor_dlkm` 构建属性相同，但原厂模块的 `vermagic` 与设备当前运行内核不同。应以匹配版本的原厂驱动和启动环境做带载对照。设备上的模块设置和分区均保持原样。

## 原厂二进制对照

| 路径 | 核对结果 |
| --- | --- |
| `sc8517_cp_set_work_mode` → `sc8517_svooc_hw_setting` | 写 `0x04 = 0x36`，随后写 `0x2c = 0xd1`。 |
| `sc8517_cp_set_work_start` | 在 `0x02 = 0x78` 的关断状态进入启动，依次写 `0x02 = 0x7a`、`0x02 = 0x7b` 和 `0x04 = 0x36`。关断写入 `0x02 = 0x7a`、`0x02 = 0x78` 和 `0x04 = 0x06`。HakiOS 在解除看门狗前额外确认 MOS 已关闭。 |
| `oplus_ufcs_watchdog` | 先通过 `0x138` 查询工作状态，工作时查找 `0x13e` 续期函数。原厂 SC8517 的公开和二进制分发表均无该回调。 |
| `oplus_comm_check_shell_temp` | 充电场景、量计温度范围、动态温区上界、严格小于 15 °C 的温差以及低于 25 °C 的 BMS 补偿，与 battery-92 的宿主温度选择相符。 |

这些证据确认现有 HakiOS 启停顺序，无需为 SC8517 添加推测性的周期寄存器写入。原厂持续带载时的物理看门狗机制仍待取证。[OnePlus SC8517 驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c) · [历史带载边界](battery-67.md#物理看门狗)
