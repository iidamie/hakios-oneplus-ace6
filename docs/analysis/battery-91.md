# PLQ110 UFCS 动态充电曲线与温度输入

## 曲线选档与推进

同机设备树的 `ufcs_charge_oplus_strategy` 包含 6 个 SOC 档、7 个温区和 330 行曲线。内核源码保留每行的 VBUS、电芯阈值、IBUS、持续时间及末档标志。42 组中的 21 组为独立曲线，其余使用内容完全相同的曲线。数据包括阈值相同而电流逐档降低的行，必须保持原顺序。

同机模块 `puc_strategy_init`（`0x1a87fc`）使用 UI SOC。只有当前 SOC 找不到档且与允许充电时的 SOC 相差至多 1 个百分点时，才使用保存的 SOC 重新选档。对这张表，能回退的边界是 91% 回到 90%。温区取自 `common` 项 14，可由上层已确认的温区覆盖。电芯输入是 `gauge` 项 2 的最高单电芯电压。初始档选择第一个阈值严格高于电芯电压的行，超范围时选末行。[OnePlus 公开参考实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/strategy/oplus_strategy_pps_ufcs_curve_v2.c)

同机 `puc_strategy_get_data`（`0x1a904c`）在定时档到期或电压连续高于阈值超过 625 个节拍后只推进一档。实机 `CONFIG_HZ=250`，625 个节拍等于 2.5 秒。电压回落至阈值时清除连续超阈计时。定时档的 30、180、330 秒从进入该档时计算。跨过末档后不再发布电流投票，由现有监控模型请求退出。

ELF 重定位将末档三处调用解析为 `opbatt_fastchg_tail_voltage`、`opbatt_fastchg_pause_timeout` 和 `opbatt_fastchg_client_current`。原厂充电客户端持有调节投票时，末档跳过普通退出判定。其暂停条件成立时保存当前档的剩余时间，恢复后继续计时。宿主模型使用同一份客户端状态表达这两个条件，避免三次读取期间状态变化影响退出判定。模块中另有 CV 标志分支，而这张表的 CV 标志始终为零，所有末档的定时时间也为零。定时末档的暂停与恢复由独立的宿主样本覆盖。

## 公共层温度与 SC8517

同机 `oplus_comm_check_shell_temp`（`0x11900`）读取 `shell_back` 并把毫摄氏度转换为十分之一摄氏度。公开源码与同机指令均表明，它在充电场景、电池温区或温差条件不满足时使用电池温度。同机模块在补偿之后、保存 `common` 温度之前还调用 `opbatt_shell_temp_apply`。[公开公共层实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L6163-L6237)

本轮在 PLQ110 的 Android SDP 会话中被动跟踪这次调用。`shell_back` 读数为 18.777 °C，电池温度为 17.3 °C。12 次调用均收到 17.3 °C，并从 `opbatt_shell_temp_apply` 返回 36.9 °C。返回值对应同机模块中的显式覆盖开关。此前依赖 `common` 温度解释曲线选档的 Android 记录需确认当时的开关状态。HakiOS 宿主曲线要求传入有效温度。真实 `shell_back` 拟合及其发布仍需接入。

同机 `sc8517_cp_set_work_start` 确认启动写入 `0x04 = 0x36`，`sc8517_cp_get_work_status` 通过 `0x02` 确认工作。原厂有负载的旧记录只筛选三个寄存器。本轮在 Android 上验证了同时捕获 SMBus 和 I²C 总线 6、地址 `0x69` 全部读写的追踪入口及清理，SDP 预检没有命中事务。确认持续运行期间的看门狗行为仍需要覆盖原装充电器带载与退出的记录。[已有物理看门狗证据](battery-67.md#物理看门狗)
