# battery-22 · PowerLog 执行配置冲突

PLQ110 的 23G90 电池用量页依赖 `PerfPowerServices` 建立 Lite 侧 XPC 监听。早期基底恢复了原厂任务定义，但实测内核的默认 `exec_deny=PerfPowerServices` 会在执行原厂入口前返回 `EPERM`。回读实测载荷，正文为 978 字节，Stage1 按该基线展开为 1020 字节。正文没有 `exec_deny` 覆盖项。调用链见 [23G90 电池页面加载条件](../analysis/battery-21.md)。

显式启用 `--battery-usage` 时，打包入口保留原厂 Lite 和 Extended 任务，对可终止 SMC 枚举和 `exec_deny` 支持做预检，并将上游支持的空 `exec_deny=` 写入同一载荷。未选择用量功能时沿用内核默认配置。直接附加参数会使该基线展开到 1031 字节。XNU 对本轮涉及的五个数值开关支持用裸参数名表示 `1`，据此腾出十字节，保留原参数值及手动返回。

## 验证

- 宿主通过原厂任务策略回归，覆盖原厂启动和交接条件、重复写入、冲突和程序缺失。用实际 XNU 参数解析器重放基线和修复后参数，确认五项数值开关含义一致、空 `exec_deny=` 生效、`ace6_battmgr=5` 和 `loader_return_after=0` 完整。检查了 1023 字节边界。
- 复用驻留 System03、Boot、Stage1、内核和 Wi-Fi 产物。WSL 辅助卷回读与 Windows、WSL 的 XNUP 回读均通过。载荷正文 979 字节，按该 Stage1 基线展开为 1021 字节，留有 2 字节余量。本轮仍需在真机核对 `kern.bootargs`、Lite 监听、Extended 交接、用量查询应答及服务 CPU 用量。
- 电池健康页有独立的性能管理状态和 IOPS 字段检查。原厂 `AgingController` 还依赖机型电池参数，缺少任务只是已确认的配置差异。本轮保留现有热管理和电池字段行为，健康页首个失败条件及待补字段仍待现场确认。
