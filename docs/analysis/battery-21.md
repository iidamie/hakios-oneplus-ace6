# battery-21 · 23G90 电池页面加载条件

在宿主反汇编原厂 23G90 的 `BatteryUsageUI`、`powerd`、`thermalmonitord`、`launchd`、`PerfPowerServices` 及其框架，用 Mach-O 方法表、selector 引用和字典键核对调用边界。真机证据沿用 [battery-19](../progress/battery-19.md) 和 [battery-20](../progress/battery-20.md)。本轮未生成新启动载荷或启动 Darwin。

## 电池健康

后续确认了管理状态的首次发布、化学型号阈值和健康记录的首次解锁迁移，见 [battery-26](../progress/battery-26.md)。恢复专项暂缓。

- `BatteryHealthUIController.specifiers` 在 `0x2215c` 调用 `batteryDataUnavailable`，然后选择启动或清除转圈。转圈定时器每五秒请求重新加载。决定性条件位于 `BatteryUIResourceClass.batteryDataUnavailable`（`0x44998`）。
- 性能管理状态为 `0` 时直接返回数据不可用。支持 CPMS 时，状态读取返回 `4`。其余设备先读取 `com.apple.thermalmonitor.ageAwareMitigationState` 的通知状态，再回退到 PowerLog 偏好项 `perfManagementState`。这两条路径接受的值为 `1–3`。`thermalmonitord` 的 `AgingController` 注册该通知，并在 `0x100025534` 更新状态。原厂 23G90 有该任务，System03 的实体任务目录、缓存和 battery-20 隔离载荷的 RAM 缓存均无该任务。原厂可执行文件仍在 System03，离线回读的字节一致。
- 健康详情通过 `IOPSCopyPowerSourcesByType(1)` 读取第一个内置电源的 `Battery Service State`、`Battery Service Flags` 和 `Maximum Capacity Percent`。服务状态缺失时返回 `-1`，服务状态 `7` 也会进入等待。原生代码同时处理 QMax 未知、最大容量缺失和硬件认证状态未知等情况，是否继续等待取决于原厂分支。之前独立探针的 `IOPSGetBatteryHealthState` 权限错误与此处的字段读取分属不同接口。
- `powerd` 在 `0x100013ab4` 处理健康状态。从读取函数拿不到任何健康数据时，`0x100013bd8` 分支生成 `Battery Service State = 7`、`Battery Service Flags = 0x23`，没有在该分支生成最大容量。读取函数会检查已有健康数据，并在适用路径检查首次解锁及迁移数据。已有健康记录的计算路径还会对照电量计的 `Serial` 和缓存的 `Battery Serial`。Ace 6 目前发布真实容量、循环与原厂 SOH，但没有发布电池包序列号。原厂 Android 模块 `oplus_sn28z729_get_batt_sn` 有从 `0x4c` 读取 19 字节的路径，本次在原厂 Android 用 root 只读查询 `battery_sn` 和 `batt_ic_sn` 均得到空内容。尚无可用的真值可发布。

`battery-22` 真机复现转圈时，普通观察器读到的通知状态为 `0`，IORegistry 同时有真实容量、循环和原厂 SOH。原厂 `Preferences` 具有 `com.apple.private.iokit.batterydata` 与 `com.apple.private.iokit.batteryhealthstate`。`powerd` 在 `0x10000c5f0–0x10000c620` 按前一项授权过滤 IOPS 健康字段。普通观察器看到的字段缺失和独立查询返回的权限错误只适用于该观察器。设置页的 IOPS 响应和尚待补齐的健康字段需要独立核对。原厂 SOH 和 Apple 最大容量字段的含义需要分别保留。[battery-22 真机结果](../progress/battery-22.md#验证)

- **通知生产者。** `thermalmonitord` 以 `hw.model` 选择 `/System/Library/ThermalMonitor/<model>-Info.plist`。回读实际 System03，目录中只有与原厂文件逐字节一致的 `V53AP-Info.plist`。其 `contextualClampParams` 包含 `batteryParams`，但缺少创建 `AgingController` 所需的 `usesAgingController`。`0x100039970–0x10003999c` 还要求禁用标志为假。该标志由 `0x100016474` 根据原厂 `SCPreferences` 的 `kAgingControllerDisabledKey` 设置。运行中的 `AgingController` 依据电池阻抗指标与意外断电计数更新状态，并通知 PPM。仅恢复任务无法满足这些条件。
- **性能管理偏好。** 已从原厂 `PowerlogLiteOperators` 方法表及 selector 桩连通通知回调（`0x21f8b74b8`）、`logEventForwardMitigationStateWithState:userDisabled:`（`0x21f8a668c`）与 `setMitigationStateDefault:`（`0x21f8b7708`）。收到通知时读取状态，未走用户禁用分支时，状态缺失或改变才以 `setObject:forKey:saveToDisk:` 持久化到 `perfManagementState`。五指返回 Android 后，对未挂载的 Data 卷做了限量只读回读。PowerLog 容器中的 `com.apple.powerlogd.plist` 实际保存 `perfManagementState = 0`，未发现该域的 ByHost 文件。结合运行中的通知状态 `0` 和当前源码未提供 `ApplePPM.CPMSSupported`，已定位设置页的第一道阻塞。`batteryDataUnavailable` 在 `0x449b8` 遇到管理状态 `0` 时直接返回数据不可用。
- **健康数据回退。** `powerd` 的 `0x100015c28` 路径检查首次解锁，再从同一 PowerLog 容器的偏好域取 `BatterySerial`、`MaximumCapacityPercent`、`batteryServiceFlags` 和 `batteryServiceRecommended`。回读中这四项也缺失。它们会影响后续健康数据回退和缓存比对，修复性能管理状态的生产链后仍需核对授权调用方的 IOPS 结果。
- **硬件输入。** 原厂 `powerd` 在 `0x10004d050` 读取 `BatteryData.Qmax`，数组路径在 `0x10004d098` 取 `firstObject`，并从 `BatteryData.LifetimeData.TotalOperatingTime` 取得该计算路径使用的电池运行时间。PowerLog 的健康诊断在 `0x1000491b4` 也只取 Qmax 第一项。设置页的 `isQMaxUnknown` 读取 IOPS 健康状态与服务标志。双电芯 Qmax 的整包语义和真机对照见 [battery-24](../progress/battery-24.md)。
- **管理状态的硬件来源。** `thermalmonitord` 在 `0x100034b14` 读取 `WeightedRa`，并在 `0x100034fa8` 查找 `IOPMUBootUPOCounter`。`AgingController` 初始化在 `0x1000248d0` 查找机型对应的 `UPOMitigationsThresholdWRa`，并按启动会话、UPO 次数及已有管理状态恢复记录。原厂设备树中的 `qcom,pmic-pon-log` 从两个 SPMI SDAM 读取上电、关机及故障事件，现场确认其绑定。Android 的 BCL 级别是瞬态限流输入。尚未证实 PON 事件中有等价的电池意外断电计数，也没有证据表明 SN28 的电池容量或 SOH 能作为 `WeightedRa`。[OnePlus PON 日志绑定](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/kernel_platform/qcom/opensource/devicetree/bindings/soc/qcom/qcom%2Cpmic-pon-log.yaml)
- **健康容器与数据采集器。** 实际 Data 卷只有 `/var/MobileSoftwareUpdate`，其 `Hardware/Battery` 子目录缺失。原厂 23G90 的 `var.skel` 也只预建父目录。`powerd` 在 `0x10000f4d8` 通过 CFPreferences 从该子目录读取健康偏好，并在具有可写入的健康记录时从同一容器同步。另有 BDC（Battery Data Collection）目录管理路径。BDC 在 `0x10003c068–0x10003c078` 要求电源服务提供非空 `Serial`，缺失便退出，早于 `0x10003cd24` 的建目录调用。该调用使用 BDC 专属的 `BDC_Data_Storage_Path`，其中包含 `/var/db/Battery/BDC` 的默认配置。手工建健康容器既无法满足 BDC 的电池标识要求，也无法让设置页收到性能管理状态。

## 电池用量

- `BatteryUsageUI` 在 `0xacb4` 调用 `PLBatteryUsageUIQuery`，后者进入 client ID 50 的 `PLQueryRegistered`。PowerLog 同步请求使用 `com.apple.powerlog.plxpclogger.xpc`。`PerfPowerServices` 的入口在 `0x100000884` 调用 `+[PowerlogCore setupCore]`，`PLXPCRelay` 在 `0x1dbd1d504` 建立 Lite 侧监听并用 Extended 端点转发。
- 原厂 `launchd` 从 `/System/Library/xpc/launchd.plist` 读取 `LaunchDaemons`。上轮真机日志确认 RAM 缓存目录挂载成功。离线回读确认 Lite 和 Extended 的原厂任务定义都在实际 RAM 缓存。Lite 的实体任务文件缺失，当前尚无指向必须同时存在实体文件的调用证据。既有实机采样仍未捕获生产者、用量数据库或 Extended 交接文件。SpringBoard 的同步等待能证明客户端正在等待，无法区分任务导入失败、启动失败或进入监听前退出。
- 后续对实际载荷使用的 XNU 反汇编确认，`exec_deny` 默认值精确匹配 `PerfPowerServices` 的程序名，`exec_extract_strings()` 在 `0xfffffff007923a0c` 返回 `EPERM`，早于 Lite 入口与 XPC 监听。该载荷没有显式覆盖此参数。这个拒绝点已在打包入口修正。此前未标目标的 `posix_spawn` 错误仍无法逐条归因。[battery-22](../progress/battery-22.md)
- K90 在 26.6.2 修正了空 SMC 键表的终止语义，并移除 `REST_DENY` 的 PowerLog 项。Ace 6 的 `Ace6SMC` 已沿用 `0xB8` 和 `#KEY = 0` 的契约，使用 `--battery-usage` 恢复原厂任务，由 `battery-22` 验证 Lite 与数据库启动。K90 提交记录覆盖首页与用量服务，未记录独立健康详情的管理状态或最大容量实测。[K90 SMC 修复](https://github.com/iola1999/hackios-xnu-kernel/commit/3c7f1352a64beaac0405b9de056f1b93385f616b) · [K90 打包修复](https://github.com/iola1999/hackios-redmi-k90-annibale/commit/1cdd9218cedecc792df800f910fe6232630bcc00)

## 核对范围

- battery-19、battery-20 基线的命令行正文为 978 字节，按同一 Stage1 规则添加 42 字节前缀后为 1020 字节。battery-22 真机读取到的 `kern.bootargs` 为 1021 字节，关键电池与返回参数完整。[battery-22 真机结果](../progress/battery-22.md#验证)
- 普通只读观察器已在真机取得电源列表、管理状态通知、PowerLog 端点与进程证据。返回后从未挂载的 Data 卷复核磁盘偏好，只记录管理状态值及健康字段是否存在。补充观察器已在宿主编译链接，可在后续统一验收中采集设备 `hw.model`、`ApplePPM` 及偏好的运行时落盘状态。
