# PLQ110 ADSP 接收中断和 IMU 首次出样

Ace 6 扬声器空闲时每 25 ms 轮询一次 ADSP GLINK。传感器域的注册表读取由串行 FastRPC 调用完成，DSP 回复和可复用发送缓冲区都可能等到下一次轮询。PLQ110 原厂设备树和运行时中断表确认 LPASS 的 GLINK 门铃是 IPCC client 3、signal 0，对应 GIC INTID 261。[K90 IPCC 实现](https://github.com/iola1999/hackios-xnu-kernel/blob/8df78e83a041576f8c5e8fbcd0442ca13e5659d7/xnu/files/bsd/dev/annibale/annibale_ipcc.c) · [Linux qcom-ipcc](https://github.com/torvalds/linux/blob/master/drivers/mailbox/qcom-ipcc.c)

GLINK 收包线程现在由 LPASS 门铃唤醒，等待前后检查事件代数，保留音频服务和超时检查的定时兜底。一次门铃覆盖多个帧时，QRTR 分派或收包预算耗尽后会继续处理剩余数据。QRTR 在接收锁外按顺序分派，分派期间持有重组缓冲区。FastRPC 在线路就绪、收到回复或发送缓冲区可复用时立即重新检查任务。

## 验证

- FastRPC、PLQ110 注册表后端和 SSC 协议的宿主 ASan/UBSan 回归通过。正式 Wi-Fi 内核完成 90/90 个编译单元并链接。真机本地探针沿用 motion-04 的 System03、Boot、Stage1、辅助卷、Wi-Fi 和启动参数，XNUP 回读确认只替换了内核。
- PLQ110 运行 23G90。LPASS 中断计数持续增长，传感器域处理了 3,242 笔反向调用，并读完 `lsm6dsv_0_platform.config`。accel、gyro 和 registry 均由有效的空 SUID 列表更新为非空列表。加速度计和陀螺仪各有首次样本进入内核快照链路。首样本的 SSC 状态都是 `0`，连续出样、精度、CoreMotion 和 Safari 自动横屏仍待验证。
- USB 双向各 65,536 字节比对通过，Wi-Fi 完成关联，扬声器 GPR 就绪。启动窗口共保存 95 份日志快照，最后观测到 11,770 次 LPASS GIC 中断。真机返回后确认原厂 Android 完成启动且 ADB 在线。运动传感器仍通过 `ace6_motion=1` 启用。探针只用于本地取证。
