# battery-17 · PLQ110 电池健康与用量查询

## 电池健康

iOS 23G90 的 `BatteryAlgorithmsInit` 从 `IOPMPowerSource` 读取顶层 `BatteryData`、`ChargerData` 和 `BatteryData.LifetimeData`，三者都必须是字典。已知的叶子可以缺失，服务将缺失值表示为 `NSNull`。`battery-16` 只有 `BatteryData`，无法通过字典校验。K90 曾以同一调用链定位服务启动中止，并验证了发布字典和提前注册的修正。Ace 6 本轮资料未保留对应的崩溃栈或 XPC 回复状态。[K90 的属性契约](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/6df923abf29ebeaeb20c72d51a78b56e6a418cf5/docs/progress/2026-11-23-batteryintelligenced-smc.md) · [K90 的启动时序修正](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/6df923abf29ebeaeb20c72d51a78b56e6a418cf5/docs/progress/2026-11-24-batteryintelligenced-eager-service.md)

SN28 启动采样线程前在现有电源锁内建立 `HakiosBattery`，调用 `updateStatus()` 将三层字典复制到 IORegistry，然后注册服务。收到有效读数后沿用原有数值。读数失效时撤销相应叶子并保留字典结构。未取得可用来源的 `TimeAtHighSoc`、`TotalOperatingTime`、`VacVoltageLimit` 和厂商日期保持缺失。原厂 SOH 继续使用 `Ace6StateOfHealth`，对应 iOS 页面最大容量的计算仍待验证。

## 用量卡片

23G90 的 `BatteryUsageUI` 通过 `PLBatteryUsageUIQuery` 调用 `PLQueryRegistered`。PowerLog 客户端包含 `com.apple.powerlog.plxpclogger.xpc`，原厂通过 `PerfPowerServices` 提供这个入口。`battery-16` 的 launchd 缓存中没有该提供者，仍有 `PerfPowerServicesExtended` 的 `com.apple.powerlogd.XPCService.xpc`、`powerlogHelperd` 和 `powerdatad`。原厂两项服务在 PowerlogCore 内存在转发关系。旧的构建路径有意剔除了 `PerfPowerServices`，上游和 K90 均记录过其 CPU 忙循环。尚需真机核对本轮查询在哪个入口结束、数据库能否打开，以及失败发生在转发、初始化还是应答阶段。[K90 的 PowerLog CPU 取证](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/6df923abf29ebeaeb20c72d51a78b56e6a418cf5/docs/analysis/2026-10-31-launchd-jobs-and-boot-cpu.md)

## 验证

- Clang 与 GCC 的 ASan/UBSan 回归通过。覆盖新服务注册前字典可读、重复初始化、有效与失效样本切换、其他机型首次上报时注册，以及之前的电量计、PMIC、USB 和充电状态用例。
- iOS 23G90 内核编译并链接完全部 100 个编译单元，复用原 Wi-Fi 对象。健康页、用量卡片和充电状态仍需集中验收。这一轮未生成载荷或重建系统卷。
