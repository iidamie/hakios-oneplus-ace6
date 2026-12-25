# PLQ110 定位同步等待与服务重启策略复核

复核 PLQ110 23G90 的 motion-24、motion-25 和 motion-27 采集以及构建使用的 XNU 源码，更新了任务生成脚本中对定位依赖的说明。本轮完成宿主回归，沿用已有真机结果。

## 服务退出后的两种等待

实际打包入口 `common/userland/userland/mkjobs.py` 在显式选择任务和 `--rest` 两条路径都保留 `MachServices`，并将 `fairplayd.H2` 配置为 `KeepAlive=false`、`ThrottleInterval=600`。旧注释称 `locationd` 已不再请求此服务，PLQ110 实测捕获到 `locationd` 仍会向已由 `launchd` 接管的服务端口发送同步请求。

| 轮次 | 发出请求时的状态 | 观测结果 |
| --- | --- | --- |
| [motion-24](motion-24.md) | 服务已退出，队列有六条消息 | 发送期间阻塞，`locationd` 进入退出流程后返回 `MACH_SEND_INTERRUPTED` |
| [motion-25](motion-25.md) | 服务已退出，队列有四条消息 | 发送成功并进入回复等待，观察窗口内无取件或回复 |
| [motion-27](motion-27.md) | 服务已退出，队列六条，达到上限 | 捕获发送入口，观察窗口内无发送返回、取件或回复 |

XNU 的 `ipc_mqueue_send_locked()` 对普通发送在队列满时等待可用槽位。`ipc_mqueue_release_msgcount()` 在取件等路径释放槽位后可以唤醒发送者。motion-25 证明，即使队列允许写入，设置的同步查询也可能因服务未处理请求而继续卡住。motion-25 和 motion-27 的写入均正常，设置仍出现 watchdog。服务首次退出的具体触发条件待确认。

## 社区对照与宿主回归

- K90 的启动配置排除这项任务。NX789J 的定位调研讨论缺失依赖下的同步 XPC 阻塞。两者的任务配置与本轮 Ace 6 实际载荷不同。[K90 任务生成源码](https://github.com/iola1999/hackios-xnu-userland/blob/59b3bdde7aea556b401a0c230d8cf8a411ec2535/userland/mkjobs.py) · [NX789J 定位调研](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/27f726f59555058cb7d67688d584b92a2a8ec58a/docs/gps_t116.md)
- 任务生成的两个宿主用例通过，覆盖显式任务和 `--rest`。剔除文档字符串后，改动前后的 Python 语法树一致。
- 核对 motion-25 的宿主测试嵌入了仓库当前的物理拷贝实现。用 Clang 和 GCC 分别重新编译并运行 ASan/UBSan 测试，两个编译器下的七组用例均通过。K90 `b5r73` 与 NX789J `trial-124` 分别提供了同类冷页写入修复的真机证据。[K90 批 24 验收](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/5190326a92ec1122fa7c4e16f43ddcbc48648bc3/docs/progress/2026-11-28-batch24-results.md) · [NX789J 问题记录](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/27f726f59555058cb7d67688d584b92a2a8ec58a/docs/issue_tracker.md)
