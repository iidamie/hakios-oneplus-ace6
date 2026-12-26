# battery-22 · PowerLog 执行配置冲突

PLQ110 的 23G90 电池用量页依赖 `PerfPowerServices` 建立 Lite 侧 XPC 监听。早期基底恢复了原厂任务定义，但实测内核的默认 `exec_deny=PerfPowerServices` 会在执行原厂入口前返回 `EPERM`。回读实测载荷，正文为 978 字节，Stage1 按该基线展开为 1020 字节。正文没有 `exec_deny` 覆盖项。调用链见 [23G90 电池页面加载条件](../analysis/battery-21.md)。

显式启用 `--battery-usage` 时，打包入口保留原厂 Lite 和 Extended 任务，对可终止 SMC 枚举和 `exec_deny` 支持做预检，并将上游支持的空 `exec_deny=` 写入同一载荷。未选择用量功能时沿用内核默认配置。直接附加参数会使该基线展开到 1031 字节。XNU 对本轮涉及的五个数值开关支持用裸参数名表示 `1`，据此腾出十字节，保留原参数值及手动返回。

## 验证

- 宿主通过原厂任务策略回归，覆盖原厂启动和交接条件、重复写入、冲突和程序缺失。用实际 XNU 参数解析器重放基线和修复后参数，确认五项数值开关含义一致、空 `exec_deny=` 生效、`ace6_battmgr=5` 和 `loader_return_after=0` 完整。检查了 1023 字节边界。
- 复用驻留 System03、Boot、Stage1、内核和 Wi-Fi 产物。WSL 辅助卷回读与 Windows、WSL 的 XNUP 回读均通过。PLQ110 真机的 `kern.bootargs` 为 1021 字节，距 1023 字节上限有 2 字节余量，`ace6_battmgr=5` 与手动返回参数有效。USB 双向各验证 64 KiB，Wi-Fi 关联成功。五指返回后 Android 完成启动，原厂电量计驱动重新绑定。
- **电池首页结束加载。** 用户确认页面显示“用量将随着 iPhone 使用显示”。Lite 进程持续可见，12 次 CPU 采样为 0.1%–17.2%，末段约 0.1%。五个 Mach 端点查找返回发送权，且发现带 SQLite 文件头的用量数据库。短时采样内未观察到 Extended 进程或交接文件。历史用量曲线和 Extended 交接仍待验证。
- **电池健康仍复现转圈。** IORegistry 持续发布原厂 SN28 电量计读数，循环次数为 374，学习满充容量为 3191 mAh，原厂 SOH 为 94%。性能管理通知状态与返回后只读回读的 PowerLog 偏好值均为 `0`。设置页在这个状态下直接进入加载。后续 IOPS 健康字段需用原厂调用方的权限边界核对。[23G90 电池页面加载条件](../analysis/battery-21.md#电池健康)
