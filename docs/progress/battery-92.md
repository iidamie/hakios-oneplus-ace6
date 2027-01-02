# battery-92 · PLQ110 UFCS 原厂温度选择与末档退出

用户确认 `opbatt` 来自自行安装的第三方 KernelSU 快充优化模块。Android 只读检查确认 `fopbatt` 已安装且当时无禁用标记。设备上的充电内核模块与此前分析的二进制一致。此检查用于确认当前证据来源，历史带载采集的模块状态仍未确认。[同机温度记录](../analysis/battery-91.md) · [历史带载记录](../analysis/battery-67.md)

## 宿主实现和回归

- 移除第三方客户端维持末档和暂停超时的分支。保留 PLQ110 设备树的 42 组曲线和全部 330 行。连续超阈计时在电芯电压回落至阈值时复位，曲线越过末档后停止发布电流投票。
- 模型按 OnePlus 公共层规则选择量计温度或有效的 `shell_back` 样本，覆盖充电场景、温区边界、温差和 BMS 低温补偿。宿主用同一结果驱动曲线选档和 UFCS 动态温控投票，连接器与 BTB 保护仍独立判定。[OnePlus 公共层](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c)
- 对照公开源码核实 4 A 初始阻抗检测使用 OnePlus 的 `LIMIT_FCL_VOTER`。保留该分支，并验证有无此投票时，动态硬上限都能立即降低 PDO 请求。过往同机 PDO 轨迹继续用作回归样本。[OnePlus UFCS 电流工作项](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c)
- Clang 和 GCC ASan／UBSan 电池宿主回归通过。本轮在 PLQ110 上仅做 Android 只读检查。23G90 最新真机结果仍为 [battery-90 空载 BYPASS 调压](battery-90.md)。

## 带载验证前的取证

需要在运行匹配原厂充电驱动的同机 Android 上，记录原装充电器从接入、稳态到拔线的 SC8517 全寄存器事务，核对采集是否丢事件，并同步记录 VBUS、IBUS、量计温度和实际 `shell_back`。battery-93 确认 `fopbatt` 会替换分区里的驱动，因此还要核对运行环境的模块来源。当前源码已确认外壳温度的输入选择规则，`horae` 拟合的场景切换与系数、23G90 实际温度发布，以及 SC8517 带载时的看门狗服务机制仍待验证。[原厂驱动对照](battery-93.md) · [温度采样链](../analysis/battery-84.md)
