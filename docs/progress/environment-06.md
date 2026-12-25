# PLQ110 自动亮度目标与显示因子排查

## 真机结果

- PLQ110 / iOS 23G90 完成 RAM 启动。USB 双向各校验 65,536 字节，采集 29 份 CRC 校验通过的控制台快照。定时返回关闭，采集结束后确认 Android 启动完成。
- AABC 共记录 62 次光度计算。遮挡时滤波照度降至约 1 lux，可信照度在该段维持约 95 lux。重新照亮后可信照度最高升至 118 lux，计算目标从约 105.5 升至 107.7 nits。已采集样本的调暗限制为 `kDimRestrictionUnrestricted`。
- 光照变化期间未捕获 `UpdateDisplayBrightness_Block6` 的入口、亮度渐变或新的面板 DCS 写入。随后观测到系统背光请求和 DBV 109 至 2875 的面板写入。该段确立请求到面板的路径可用，操作来源尚未独立核实。

## 源码与实测边界

- 23G90 AABC 在更新当前环境照度后，要求对象偏移 `0x168` 的显示因子大于零，才将计算结果交给亮度更新函数。该字段初始化为零。原生 `SetDisplayFactor` 记录输入因子和 `reasonActivateALS`。显示注册会读取 `DisplayBrightnessFactor`，其中一处读入的是另一个字段 `0x118`。本轮过滤器未采集因子日志，运行时显示因子仍待确认。
- `BLControl` 在内置显示出现时读取 `DisplayOn` 初始化显示模式。另一条路径在收到 `DisplayMode` 更新后通过 `setDisplayFactor:transitionLength:` 发送渐变时间和亮度因子。需要核对两条路径在冷启动、光感就绪以及熄屏再亮屏时的先后顺序。
- 辅助卷回读确认 `libhakios-backlight.dylib` 配置给 SpringBoard。同一次引导报告找不到 `BLSHOSDisplayInterface` 的对应方法，兼容库保持原样退出。`Failed to load ALS placement` 也未阻止 AABC 采纳光感数据和重算目标。K90 和 NX789J 的记录分别提供原生背光接口与屏下光感差异的参考。 [K90 显示电源路径](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/6df923abf29ebeaeb20c72d51a78b56e6a418cf5/docs/analysis/2026-11-30-ro-sleep-wake.md) · [NX789J 屏下光感记录](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/983e37628dbc24e7e64622d621de0b0daad4566b/docs/issue_tracker.md)

## 宿主验证

- 背光请求处理 66 项与 DCS 13 项通过。辅助卷及 XNUP 回读通过，继续复用 System03、Boot、Stage1、Wi-Fi、内核与环境光桥。自动亮度仍待修复。
