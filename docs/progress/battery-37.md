# battery-37 · PLQ110 SDP 电池认证、CV 记录与投票

## 已接入

- 增加显式资格模式 --battery-sdp-policy（内核参数 ace6_battmgr=7）。保留已有模式 6 的行为。新模式在 SN28 GENI worker 中使用启动固件的 SMEM 条目 418，按原厂顺序校验实体电量计。空条目、传输失败或比对失败都无法通过认证。SN28 样本失效后撤销认证结果。ADSP AUTH 和 HMAC 仍作为独立读回，认证输入和应答不进入日志。[OnePlus SN28 认证](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_sn28z729.c#L1424-L1587)
- 在发布 UFS 设备及启动存储队列前读取 LUN 5。校验容量、应答 LUN、两份 GPT、分区名称和类型，再读取 oplusreserve1 分区内偏移 0x48a51f 处的 28 字节记录。原厂 Android 在同一设备上读到记录 200／20／120，分属循环数、每电芯 FV 降额和 VCT 修正。基于当前循环数和原厂设备树计算降额预览。原厂运行时 dec_delta 尚无对应提供者，预览使用未调整的基准。VCT 预览不写回 SN28，UFS 记录也不回写。[OnePlus CV 降额状态机](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L2247-L2315)
- 增加输入挂起、输出禁止、ICL、FCC 和 FV 的独立投票汇总。当前接入 SDP ICL 及 FCC 规格候选、输入挂起读回、满充和保护禁止条件。缺失的输出允许和有效 FV 仍阻止充电使能。原厂 Android 的用户暂停和过压 FV 由独立投票提供。[OnePlus 有线投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L2962-L2996)

## 验证

- Clang 和 GCC ASan／UBSan 回归通过。新增覆盖 SMEM 越界、条目缺失及截断、SN28 认证顺序和传输失败、CV 记录拒绝与按循环数调整、投票缺失与有效零值。UFS 模拟共 1283 项通过，含新增的 LUN 5 正常读取、容量异常、错误 LUN、备份 GPT 损坏、分区缺失、类型不符和分区范围不足。
- 23G90 内核完成 104／104 个编译单元并链接。沿用已记录的 Wi-Fi 对象。基于上一轮展开参数把 ace6_battmgr=6 改为 7，候选长度仍为 1021／1023 字节。该参数尚未生成 XNUP 读回。
- Android 原厂读回时为 100%／Full。本轮未启动 HakiOS，未执行充电器 SET。实际充电前仍需接齐用户暂停、原厂温区与壳温、动态过压 FV、VCT 状态及退出闭环。集中真机验收需在电池具备充电需求时核对 CHGR 和电池电流，并覆盖拔插停充和五指返回 Android。
