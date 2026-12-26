# battery-24 · 整包 Qmax 与 23G90 电池健康

`battery-23` 按物理电芯顺序发布 Qmax。原厂 23G90 的 `powerd` 只读取该数组的第一项，第一节电芯读数较高时会高估整包的化学容量。OnePlus `POWER_SUPPLY_PROP_ENERGY_FULL` 读取两路 `SN28Z729` Qmax 后取较低值。PLQ110 原厂 Android 回读为 3603 mAh，与上一轮的两路总和 7213 mAh 吻合。HakiOS 现在以同样的整包口径发布单项 `BatteryData.Qmax`，物理电芯顺序和原始读数保留在 `BatteryData.Ace6CellQmax`。两项属性都需要完整的两路采样。学习满充容量沿用 SN28 的独立读数。 [OnePlus 原厂 `energy_full` 实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_gki.c#L841-L845)

复核 K90 的 SMC 和 PowerLog 修复，Ace 6 的对应实现已在 `battery-22` 验证电池首页结束加载。进入健康详情仍依赖平台性能管理状态。从与当前设备启动分区摘要一致的 `vendor_boot` 提取 `pmic_pon_log` 并反汇编，确认原厂驱动读取 SDAM 环形事件记录，解析欠压、PMIC 故障及热重启等事件。日志中的 `Warm Reset Count` 是事件载荷，现有证据无法将其视为电池意外断电累计值。原厂 PON 事件、瞬态 BCL 限流与 iOS 老化管理的保护语义分别核对，尚无可验证的直接映射。[23G90 健康页调用链](../analysis/battery-21.md#电池健康)

## 验证

- Clang++ 和 G++ IOKit 回归覆盖两种电芯顺序、缺失单路时省略两项属性和原有容量发布。SMC 目录回归和 XNU 启动参数重放通过。
- 23G90 内核完整编译并链接 101 个单元，沿用已验证的 Wi-Fi 对象。未重新打包或启动 Darwin，整包 Qmax 的真机发布和健康页仍待验收。
