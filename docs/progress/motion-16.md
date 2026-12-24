# PLQ110 定位服务设置页卡死

在 PLQ110 的 iOS 26.2（23G90）上复用 [motion-15](motion-15.md) 的 System03、内核、运动与罗盘桥接、Wi-Fi 工件和完整启动参数。只在 RAM 辅助卷更新了诊断探针与日志转发。APFS、XNUP 回读和 USB 双向各 65,536 字节校验通过。

## 真机复现

- 用户在「隐私与安全性」里未看到「定位服务」一项。设置搜索可以找到该入口，点搜索结果后设置界面卡死，系统手势和清理后台仍可用。这条复现路径不经过指南针的弹窗。
- 内核记录 `runningboardd` 两次以 `0x8badf00d` 终止 `Preferences`。已有记录确认进程被系统守护程序因超时终止，缺少终止前设置主线程的栈，尚无法确定其等待对象。
- `locationd` 启动时对指南针计算的授权上下文是 `BigSwitch=0`，并记录了缺少持久化开关值。测试应用查询 `locationServicesEnabled` 的后台调用在整个观察期内没有返回，应用授权回调为 `denied`。本轮收到 55 条原始磁场读数，公开航向回调和磁北样本均为 0。

## 定位守护进程写入异常

启动阶段 `locationd` 收到 `SIGABRT`，随后重启。按 23G90 的 dyld cache 与可执行文件解析调用栈，`NSConcreteFileHandle` 的 `writeData:` 在 `allSecondaryCombined` 路径抛出异常。将本程序栈帧还原到 `0x1008697ac` 可见该调用，上一层 `0x1011712cc` 的路径参数来自 `0x102487430` 的同名字符串。K90 在同一文件也记录过写入异常。[K90 文件写入调查](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/6df923abf29ebeaeb20c72d51a78b56e6a418cf5/docs/analysis/2026-11-24-sysdic-ufs-dma-corruption.md#5-locationd-写入异常)

五指返回后 ADB 确认 Android 完成启动。只读检查 iOS Data 活动 APFS 检查点，空闲 7,134,097,408 字节。该结果表明返回后数据卷仍有空间，无法据此确定此前单次写入的错误码。已检查的路径中未找到该文件或匹配的系统崩溃报告。

当前采集缺少写入失败的具体错误以及 `Preferences` 卡住时的线程栈。应分别核对这两个边界，判断是否同源。采集预算在部分进程的启动阶段提前耗尽，因此后段日志的缺失不能用来判断请求是否发生。定位服务设置页和系统指南针均未通过验收。
