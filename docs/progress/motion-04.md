# PLQ110 FastRPC 续传和 SSC 真机对照

## motion-04 反向请求续传

按 Qualcomm 的 Android listener 协议实现 handle 3 的方法 5。若 `next2` 返回的反向请求超过首段 32 KiB，先保留已收到的前缀，再用同一反向 context 和字节偏移调用 `get_in_bufs2`。两段拼齐后才分派请求。两会话独立持有在途状态，总输入上限为 96 KiB。首个 `next2` 使用原厂 listener 的无上次结果值 `-1`。[Qualcomm listener 源码](https://github.com/quic/fastrpc/blob/cee3789/src/listener_android.c) · [方法 5 的线协议](https://github.com/quic/fastrpc/blob/cee3789/src/adsp_listener_stub.c)

## 验证

- FastRPC 和 SSC 的宿主 ASan/UBSan 回归通过。新增用例核对续传的 context、偏移、长度和 DMA 缓冲边界。23G90 Wi-Fi 内核完成 90/90 个编译单元并链接。
- 本地诊断载荷沿用 motion-03 的 System03、Boot、Stage1、辅助卷、Wi-Fi 和 cmdline。PLQ110 运行 23G90，USB 双向各 65,536 字节比对通过，Wi-Fi 完成关联，扬声器 GPR 就绪，随后返回原厂 Android。
- 57 份启动窗口快照确认 sensors PD 从 `next2` 收到了反向调用，并成功读取 `sns_reg_config`、`sns_reg_version`、`parsed_file_list.csv` 和 accel、gyro 默认注册表项。记录到的 32 笔 sensors PD 反向调用均使用首段缓冲。accel 与 gyro 的初始 SUID 为空，窗口内未收到实际样本。临时调用观测代码保留在本地诊断载荷。
- 返回 Android 后在同一台 PLQ110 上用 Ace 6 的 SSC 编解码器查询 ADSP 节点 5、服务 400。registry 查询返回非空 SUID，accel 和 gyro 在 `default_only` 省略、置 `false`、置 `true` 三种请求下均返回非空 SUID。这个对照验证了查询报文和解析在原厂环境下可用。HakiOS 下注册表读入后的硬件探测、出样、CoreMotion 和自动横屏仍待验证。
