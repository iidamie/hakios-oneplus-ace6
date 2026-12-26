# battery-19 · PowerLog 启动和用量数据交接

[battery-18](battery-18.md) 真机确认 SN28 健康字典和 SMC 枚举可以读取，电池页仍持续加载。在该轮进程采样中未见 PowerLog 生产者，SpringBoard 的 PowerLog 客户端在等待同步 XPC 回复。

离线核对原厂 23G90、System03 和 RAM launchd 缓存后，在显式 `--battery-usage` 路径恢复两项原厂任务定义。Lite 保留 `KeepAlive=true`、`mobile` 用户和三个 Mach 服务。Extended 保留 `/var/mobile/Library/Caches/powerlogd.launchd` 的 `PathState` 与两个 Mach 服务。旧路径还原 Lite 时去掉了它的启动规则，既有 System03 也未保留 Extended 的文件触发规则。两份任务通过同一缓存发布，打包前检查程序、标签及所有 Mach 服务冲突。

23G90 的 `batteryintelligenced` 读取部分 PPS 时序数据前会发出 `XPCCacheFlush` 并调用 `PerfPowerServicesGetData`。电池健康详情页是否卡在这条路径，还需要对照请求与应答。取证分别记录原厂 PowerLog 进程、交接文件、数据库文件头，以及 `IOPSGetBatteryHealthState` 的返回；后者是独立的电源健康接口检查，不能作为设置页面回复的替代。

## 验证

- 宿主回归通过。覆盖原厂两项启动条件、无关任务保留、重复打包、任务标签或 Mach 服务冲突和程序缺失。
- 本轮复用 battery-18 已编译内核、System03、Boot、Stage1、Wi-Fi 及实际启动参数。辅助卷和载荷回读通过。PLQ110 实测 USB 双向各 64 KiB，Wi-Fi 关联成功。
- 用户仍复现页面持续加载。采样未见 Lite 或 Extended 进程，三个数据库路径及交接文件均未检出。SpringBoard 仍出现 PowerLog 同步 XPC 等待。System03 两个原厂可执行文件均存在、可执行位正确、字节与原厂一致。单靠恢复任务启动条件还不足以恢复页面，需区分 launchd 注册、启动失败和短时退出。
- `batteryintelligenced` 完成服务初始化并接受了 SpringBoard 的连接。独立观察器的 `IOPSGetBatteryHealthState` 在 1 ms 内返回 `kIOReturnNotPrivileged`，仅反映该观察器的调用结果。设置页自身的健康查询是否得到回复仍待确认。
- 归档 66 份控制台快照，返回 Android 后确认开机完成和 SN28 驱动重新绑定。下一次集中取证可用已在宿主编译的只读探针，核对物理任务文件、已保存的禁用状态及五个 Mach 端点的查找结果。该探针未加入发布载荷。
