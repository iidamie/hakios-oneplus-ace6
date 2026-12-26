# battery-18 · PLQ110 PowerLog 启动与电池页面

## 用量统计

23G90 的 `PerfPowerServices` 提供 `com.apple.powerlog.plxpclogger.xpc`，并通过 PowerlogCore 与 `PerfPowerServicesExtended` 交接。K90 后续真机确认，`PowerlogLiteOperators` 遍历 SMC 键时只会在 `SMCGetKeyFromIndex` 返回索引越界后结束。原先统一返回 `0x84` 会使该循环持续占用 CPU。Ace 6 本地 23G90 `libSMC` 同样将结构调用结果 `0xB8` 转为 `-4`。K90 在补齐该返回语义后恢复了原厂 PowerLog 任务，设置页完成加载。[K90 内核修复](https://github.com/iola1999/hackios-xnu-kernel/commit/3c7f1352a64beaac0405b9de056f1b93385f616b) · [K90 打包变更及实测](https://github.com/iola1999/hackios-redmi-k90-annibale/commit/1cdd9218cedecc792df800f910fe6232630bcc00)

PLQ110 注册只读 AppleSMC 用户客户端。`#KEY` 的读取返回零个可枚举键，索引查询返回 `0xB8`，未实现的键返回 `0x84`，写入及其他命令返回不支持。此接口提供空目录语义，Ace 6 的真实电池数据继续通过 SN28 与 `IOPMPowerSource` 发布。

Direct Metal 打包入口用 `--battery-usage` 显式选择本轮功能，要求现有 UFS System、可写 Data 及支持有限 SMC 枚举的内核。该选项在辅助卷的 launchd 缓存恢复原厂 `PerfPowerServices` 任务，按需启动，保留原厂进程和 Mach 服务。System03 不需要重建。健康页沿用 [battery-17 的发布修正](battery-17.md)。

## 验证

- Clang 与 GCC ASan/UBSan 宿主测试通过，覆盖空目录、查询范围、未知键、写命令拒绝、参数长度及客户端关闭。23G90 内核编译链接 101 个编译单元，复用已验证的 Wi-Fi 对象。
- PLQ110 真机运行 23G90 后仍复现页面持续加载。本轮仅验证了实际健康属性发布、健康服务存活和 SMC 枚举协议。观察器持续读到三个字典、SN28 满充容量 3191 mAh、循环 374 次和原厂 SOH 94%。`batteryintelligenced` 在可见采样中保持 PID 156，SMC 索引返回 `0xB8`，键数为零。
- 进程采样没有捕获 `PerfPowerServices`、`PerfPowerServicesExtended`、`powerlogHelperd` 或 `powerdatad`。在观察器所查的容器路径下未发现用量数据库。SpringBoard 采样栈显示 PowerLog 卡在同步 XPC 回复等待。现有日志缺少对应 launchd 任务状态、进程退出原因和设置页的健康查询回复，不能由进程采样排除短时启动。
- 离线读回确认 System03 的文件和缓存均缺少 Lite 任务，只有 RAM 缓存新增了该任务。原厂 Lite 任务的 `KeepAlive=true` 在本轮被移除，System03 的 Extended 任务也缺少原厂的 `KeepAlive.PathState`。需要恢复并集中验证这两项启动条件。
- 82 份 CRC 校验控制台快照已归档。USB 双向各 64 KiB、Wi-Fi 关联、返回 Android 及原厂 SN28 驱动重绑定均已确认。该载荷禁用了定时返回，控制台未捕获返回手势。
