# PLQ110 ADSP 传感器 RFS

## motion-03 QRTR 文件服务

PLQ110 原厂 Android 的传感器域同时使用 FastRPC 与独立的 ADSP RFS。原厂 `sscrpcd` 打开 `/dev/fastrpc-adsp-secure`，`tftp_server` 提供 QRTR 文件服务，`hlos_rfs/shared/sensors` 有单独的 v1 注册表入口和配置。两套注册表保留各自的原厂内容和路径。原厂文件树中同样未找到 `oemconfig.so`。

复用 K90 的 ADSP TFTP 实例 2 和数据包协议。服务只处理 ADSP QRTR 节点 5 的传感器文件请求。读取和写入由 FastRPC 服务线程执行，QRTR 回调只交接数据。读传输持有文件快照。写传输末块完成校验后，才替换启动内存中的目标文件。沿用 `ace6_motion=1` 开发入口。[K90 ADSP TFTP 源码](https://github.com/iola1999/hackios-xnu-kernel/commit/af7b884)

## 验证

- 宿主 ASan 和 UBSan 回归覆盖读取选项、数据窗口、重复及乱序块、路径范围和写入失败时保留已存在的内容。SSC 协议回归通过。23G90 Wi-Fi 内核完成 90/90 个编译单元并链接。
- System03、Boot 和 Stage1 沿用 torch-02 基线。辅助卷和 XNUP 的文件回读一致。PLQ110 启动 23G90 后，USB 双向各通过 65,536 字节校验，扬声器 GPR 就绪，Wi-Fi 完成关联。
- QRTR 在 ADSP 节点 5 发送了实例 `0x201` 的服务公告，root 和 sensors PD 均完成 init2。56 份启动快照内没有观测到 RFS RRQ 或 WRQ，accel 与 gyro 的 SUID 仍为空。RFS 对实际出样的作用待确认。
- 回到 Android 后逐一核对 58 个 ADSP 固件文件的 SHA-256，全部匹配本轮 Boot 内的固件。剩余排查聚焦 sensors PD 完成 listener 注册后如何选择 registry 路径。CoreMotion 和自动横屏仍待接入。
