# battery-05 · SN28Z729 重复 START 时序

[battery-04](battery-04.md) 在 SOC 标准字读取的寄存器 ACK 之后首次观察到 SDA 为低。寄存器 ACK 结束时，`xg_send()` 拉低 SCL。原先的 `xg_start()` 随即释放 SDA 和 SCL，省略了该低电平阶段的显式延时。I²C Standard-mode 的 SCL 低电平下限为 4.7 µs。Linux 的 GPIO I²C 实现也在释放 SDA 和释放 SCL 之间留出延时。[NXP UM10204 §6](https://www.nxp.com/docs/en/user-guide/UM10204.pdf) · [Linux i2c-algo-bit](https://github.com/torvalds/linux/blob/master/drivers/i2c/algos/i2c-algo-bit.c)

标准字和 `DA_STATUS1` 回读在重复 START 时先释放 SDA，等待 5 µs 后释放 SCL。原有的 SCL 拉伸检查、SDA 占用检查和重复 START 建立时间继续生效。普通 START 和 STOP 的时序保持原有设置。若 SDA 仍低，返回原有 `XgBusy`，此路径不会追加 STOP 或发出时钟恢复脉冲。

## 宿主和构建

新增的波形断言记录 ACK 对应的 SCL 下降到再次释放之间的时间。原实现未通过该断言。修复后 Clang 和 GCC 分别通过 337 项 SN28 检查、20 项电源属性契约检查、37 项公共电池场景和 PMIC GET／GLINK 回归，启用 ASan 和 UBSan。测试覆盖标准字、`DA_STATUS1` 回读和重复 START 时 SDA 仍低的错误传播。23G90 内核 100 个编译单元均已构建并链接。

## PLQ110 · iOS 26.2 23G90 真机

内核 `c6d2a751` 完成一次 RAM 启动。XNUP 回读确认复用 System03、Boot、Stage1、辅助卷、Wi-Fi 和 1020 字节展开后的启动参数。与 `battery-04` 对比，重新链接的 USB 对象只有 DWARF 路径字符串变化，其余非电量计对象内容一致。运行态 USB 双向分别通过 65,536 字节校验。PMIC 报告 SDP 在线，电压 4.667 V，电流 1.487 A。

采样达到第 48 组有效数据，超过前两轮的失败窗口。本轮窗口内未记录 `XgBusy`、其他采样失败或数据过期。留存样本的两路电芯和整包电压一致，例如第 48 组为 4048／4050 mV，整包 8097 mV。SOC 为 72%，与启动前 Android 一致。此结果验证了本轮单次启动中的持续采样。现场未测量物理边沿，SDA 曾由哪个器件拉低仍无直接证据。

保留的 94 份控制台快照覆盖约 4 分 52 秒。ADB 确认设备返回后完成 Android 启动。本轮快照与重启后的控制台均未捕获五指退出标记，退出方式无法从日志确认。
