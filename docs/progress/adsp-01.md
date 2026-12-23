# PLQ110 ADSP 公共层与驱动生命周期

此前板级音频线程拥有 ADSP 固件、GLINK 和 FastRPC。启动依赖 `speaker=1`，SSC 还要等 AudioReach 和功放初始化完成。现在由板级启动入口选择客户端，只要音频或运动传感器有一个启用，就启动一次 ADSP。[板级启动入口](../../hackios-xnu-kernel/xnu26/files/bsd/dev/board/drivers.c)

| 目录 | 职责 |
| --- | --- |
| `ace6/adsp/` | 固件和 PAS 生命周期、电源和 DMA 映射、GLINK/IPCC、GPR、QRTR 关停协议 |
| `ace6/adsp/fastrpc/` | FastRPC 会话、调用和 `apps_std` 反向请求 |
| `ace6/adsp/rfs/` | 通过 QRTR 传输传感器文件，与 `apps_std` 共享注册表后端 |
| `ace6/audio/` | AudioReach、扬声器和麦克风，包含音频 GPR 应答规则 |
| `ace6/motion/` | SSC 服务发现、订阅、加速度计和陀螺仪快照 |

共享工作线程在 GLINK 建立后启动已启用的客户端。SSC 独立发起 QRTR 查询并启动 FastRPC。音频客户端等待自己的 GPR 通道就绪，音频初始化失败或 GPR 关闭时只结束音频客户端。FastRPC 和 RFS 在同一线程上处理共享注册表，保持文件写入和句柄生命周期串行。[客户端接口](../../hackios-xnu-kernel/xnu26/files/bsd/sys/ace6_adsp.h)

退出时先停止客户端并排空主机侧请求，再关闭 GPR 通道并执行 ADSP 的既有关停流程。PCM 和 FastRPC 各有 DMA 域，安全停机后才解除映射。启动前的部分映射失败先回滚，无法确认 DMA 已停止时保留原有的资源保护和返回判断。[ADSP 生命周期](../../hackios-xnu-kernel/xnu26/files/bsd/dev/ace6/adsp/ace6_adsp.c) · [目录命名迁移](namespace-01.md)

## 验证

- FastRPC、SSC、AudioReach PRM、录音 DMA 和 SoundWire 的宿主 ASan/UBSan 回归通过。23G90 Wi-Fi 内核完成 93/93 个编译单元并链接。两个真机载荷使用同一个内核和已核对摘要的 System03、Boot、Stage1、辅助卷及 Wi-Fi 产物。
- PLQ110 运行 23G90，关闭扬声器且开启运动传感器时，LPASS IPCC 正常接收，sensors PD 完成 FastRPC attach，加速度计和陀螺仪均收到首样本。35 份启动快照中未出现音频 PCM 映射或 AudioReach 初始化。Wi-Fi 完成关联，USB 双向各 65,536 字节比对通过。返回后确认 Android 已完成启动且 ADB 在线。
- 同一内核运行音频和运动传感器并行配置。35 份启动快照确认 AudioReach 就绪并收到首个 PCM 周期完成通知，加速度计和陀螺仪均收到首样本。Wi-Fi 完成关联，USB 双向各 65,536 字节比对通过，Android 返回后 ADB 在线。录音真机回放、IMU 连续精度和 CoreMotion 应用层仍待验证。
