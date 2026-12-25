# Ace 6 源码命名与 System03 兼容接口

内核板级驱动迁入 `xnu26/files/bsd/dev/ace6/`。ADSP 公共层、音频与运动传感器延续各自的目录和资源边界。GPU、Wi-Fi、Iris 及公共头文件使用 Ace 6 命名，构建清单与宿主用例同步更新。用户态 Metal 源码使用 `ace6_metal*` 和 `ace6_drawable*`，Mesa 的 DRM 适配层位于 `tools/mesa/ace6-drm/`。适配层的 Mesa 构建补丁随路径和内部符号一起更新。[内核构建清单](../../hackios-xnu-kernel/xnu26/direct-metal.json) · [Metal 源码](../../hackios-xnu-userland/userland/src/metal/) · [Mesa DRM 适配层](../../hackios-xnu-userland/tools/mesa/ace6-drm/)

## 兼容接口

| 接口 | 消费者 |
| --- | --- |
| `AnnibaleGPU`、`AnnibaleGPUUserClient`、WLAN 注册名 | 已部署的图形和 Wi-Fi 用户态及其 IOKit 匹配逻辑 |
| `AnnibaleMetal.bundle`、`AnnibaleMetalDevice`、`/hakios/lib/libannibale*.dylib` | System03 的 Metal 插件入口、辅助卷注入配置和动态加载代码 |
| `kern.annibale.*`、`/dev/annibale-*`、已有 `ANNIBALE_*` 环境变量 | 已部署的日志、驱动客户端和诊断工具 |
| `annibale_qmi_connect`、`annibale_qmi_txn_wait_ms` | 已验收的 PLQ110 `ath12k.o`，通过转发调用 Ace 6 QMI 实现 |

K90 来源引用、版权声明和历史验收记录保留原名。

## 验证

- 23G90 Wi-Fi 内核 93 个编译单元全部通过并完成链接。Metal、AIR/Mesa 26.2.5 和 VideoToolbox 用户态库构建通过。Mesa 从固定归档开始应用补丁，AIR 与 Metal 的动态库安装名与 System03 一致。
- 隔离目录中的全新 `ath12k.o` 也完成构建。对照已验收对象，外部符号表只变化两个 QMI 导入名。
- CPU、GPU、DPU、VSync、背光、Iris 路由、音频、FastRPC、SSC、显示时基和 IOSurface 宿主回归通过。
- RAM 载荷复用 `adsp-01` 的 System03、Boot、Stage1、板级标识资源、Wi-Fi 对象、固件和 cmdline。辅助卷读回比对只出现 AIR、Metal 动态库、Metal 插件和 VideoToolbox 库四处替换。
- PLQ110 运行 23G90。34 份启动快照确认 A830 服务注册、SpringBoard 打开 GPU、DPU 锁存首帧，以及新 Metal 类参与着色器链接。Wi-Fi 完成关联，USB 双向各 65,536 字节校验通过。AudioReach 完成初始化、PCM DMA 完成映射，SSC 加速度计和陀螺仪均收到首样本，Iris 字符设备完成注册。
- 录音回放、视频编解码和 Wi-Fi 吞吐量仍待应用层验证。
