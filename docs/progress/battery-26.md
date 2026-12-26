# battery-26 · 电池健康状态的生产链

电池健康页恢复暂缓。PLQ110 的既有现场样本显示性能管理通知和 PowerLog 偏好均为 `0`。原厂 23G90 设置页在读取容量和服务状态之前就因该值等待。电池首页的用量加载修复已在 battery-22 独立验收。[调用链](../analysis/battery-21.md#电池健康) · [用量页真机验收](battery-22.md)

## 性能管理

- 原厂 `AgingController` 初始化后在 `0x100024e58` 首次发布状态。无旧记录时初始化状态 `2`。状态 `1` 会启用 PPM 的 `EnableBatteryAgingModel`，状态 `3` 来自用户禁用通知。后续状态切换比较启动会话、意外断电计数和阻抗阈值。阈值按 `AlgoChemID` 或 `ChemID` 查表，查不到时有原厂默认值。
- System03 没有原厂 `thermalmonitord` 任务，现有 `V53AP-Info.plist` 也不启用该控制器。HakiOS 的 `thermald` 转发 SoC 温控压力。设置还接受 `ApplePPM` 的 CPMS 能力，当前移植缺少对应管理服务。
- OnePlus ADSP HAL 的 `qcom-battery/resistance` 读取 `BATT_RESISTANCE`，诊断路径称其为 `r_final_total`。原厂 iOS 读取 `BatteryData.WeightedRa[0]`，随后与特定化学型号的阈值比较。两者的单位、采样条件和统计语义尚未对齐。PLQ110 当前也缺少与 `IOPMUBootUPOCounter` 语义一致的已验证来源。[OnePlus 阻值读取](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L4853-L4872) · [原厂 PMIC 事件复核](battery-24.md)

## Battery Service State

- 原厂 `powerd` 先读健康容器或旧偏好。没有现存记录时注册首次解锁通知，随后尝试从 PowerLog 迁移健康数据。该路径要求 `MKBDeviceUnlockedSinceBoot()` 返回 `1`，并读取 PowerLog 中的电池标识、最大容量及服务字段。现有 PLQ110 离线回读未找到这些迁移数据。BDC 另有电池标识及存储要求。
- `0x100013bd8` 是读取结果为空时的明确分支，发布服务状态 `7` 和标志 `0x23`，该分支不生成最大容量。反汇编中的 `Skipping battery health loop due to missing auth` 位于另一个日志分支，现有现场证据未确认命中。普通观察器的 IOPS 字段缺失也无法代替设置进程的实际响应。
- 核对 K90 顶层 `79a030a` 固定的内核 `9c4ad31` 和用户态 `82017b2`。其 PowerLog 修复已由 Ace 6 使用。K90 文档仍未把健康页最大容量与同轮电量计读数配对验收，所核对的源码中也未找到可直接复用的管理状态实现。[K90 电池文档](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/79a030a5333fd5bd73ebc9cb79b2f9cd97a4f3d8/docs/plan/2026-12-20-charging-design.md#8-电池健康与-ios-数据)

## 验证与恢复条件

Clang++、G++ 的 IOKit 发布回归、PMIC 电源状态和策略回归、SMC 目录回归、XNU 启动参数重放以及 10 项共享缓存工具用例通过。只读观察器已在宿主链接，记录首次解锁、管理通知、容量输入和健康容器读取状态。诊断源码及二进制保留在本地。未启动 Darwin，健康页仍待修复。

恢复时先对照 PLQ110 原厂阻值、欠压事件来源与 iOS 老化模型，确认可接入的实际状态来源。随后在一次真机运行中关联首次解锁、原厂进程查询、管理通知、健康记录及设置页结果。分别记录两条链路的通过条件。
