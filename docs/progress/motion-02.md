# PLQ110 运动传感器 FastRPC

## motion-02 ADSP 会话与注册表

沿用 K90 实测的 root PD 和 sensors PD 监听器顺序。独立的 `fastrpcglink-apps-dsp` 通道使用 `INIT_ATTACH`、listener1 URI、register、init2 和 next2。SSC 的 SNS_CLIENT 上线后启动 sensors PD 会话。反向文件请求由专用线程处理。每个 PD 有独立的打开文件表和调用缓冲区。`ace6_motion=1` 是本轮显式验证入口。[K90 FastRPC 验证](https://github.com/iola1999/hackios-xnu-kernel/commit/832b78b)

按 OnePlus 设备树设置 `reg=4`、`0x1004/0x80` 和 `0x1044/0x20`。两个调用槽使用独立的 Apps SMMU 一级映射，Wi-Fi 和音频沿用各自现有的 DMA 范围。提前通知和超时都不会使调用槽可重用。调用侧停止后，沿用原 ADSP 关停结果决定能否拆除映射和释放缓冲。[OnePlus Sun 设备树](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/dsp-devicetree/sun/sun-dsp.dtsi)

注册表辅助卷输入包含 PLQ110 原厂 persist 快照、vendor 配置、21 个 ODM 配置和六项 `soc0` 属性。`devices/ace6/pack-ssc-registry.py` 校验原快照清单并拒绝重复路径。DSP 可在本次启动内写入和重命名 persist 文件，跨启动保存校准数据待后续验证和接入。System03、Boot 和 Stage1 沿用 torch-02 验证基线。

## 验证

- FastRPC 调用布局、完成标志、在途缓冲保护、反向缓冲边界、文件句柄及原厂注册表的宿主用例通过 ASan 与 UBSan。motion-01 SSC 协议回归通过。23G90 Wi-Fi 内核完成 90/90 个编译单元并链接。辅助卷和 XNUP 回读一致。
- PLQ110 真机启动，运行时 USB 双向各验证 65,536 字节。Root 和 sensors PD 的 attach、listener 注册和 init2 均返回成功。SSC service 400 已上线，扬声器 GPR 就绪，Wi-Fi 完成关联。Accel 和 gyro 查找均收到空 SUID，采集窗口内无样本。设备随后回到 Android，ADB 确认启动完成。
- 真机日志里的 `oemconfig.so` 查找失败也符合原厂 Android 的文件状态。Android 同时运行 `tftp_server`，K90 在 ADSP QRTR 节点启用了该文件通道。PLQ110 原厂有独立的 RFS v1 入口，后续需接入并核对固件的实际请求。
- CoreMotion 与自动横屏需要 HID/SPU 提供者，仍待接入。
