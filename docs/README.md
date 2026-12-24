# Ace 6 文档

## 1. 当前进展

- [真机验证范围](progress/ace6-status.md)
- [源码迁移与宿主回归](progress/source-migration.md)
- [ADSP PAS 关停调查与历次试验](progress/adsp-pas-shutdown.md)
- [PLQ110 ADSP 公共层与驱动生命周期](progress/adsp-01.md)
- [Ace 6 源码命名与 System03 兼容接口](progress/namespace-01.md)
- [interactive-22 用户态图形与 DPU 优化](progress/interactive-22.md)
- [interactive-23 发帧阻塞、GPU 尾延迟与 DPU 图层合成](progress/interactive-23.md)
- [interactive-24 纹理回读与 DPU 单侧合成](progress/interactive-24.md)
- [interactive-25 GPU 完成中断与 Metal 写入跟踪](progress/interactive-25.md)
- [DPU 原生 RGB10 前景合成](progress/dpu-composition-01.md)
- [PMIH010X 触感驱动](progress/haptics-01.md)
- [PLQ110 内置麦克风链路](analysis/microphone-01.md)
- [PLQ110 手电筒](progress/torch-01.md)
- [PLQ110 运动传感器 SSC](progress/motion-01.md) · [FastRPC 和注册表](progress/motion-02.md) · [ADSP RFS](progress/motion-03.md) · [FastRPC 续传和 SSC 真机对照](progress/motion-04.md) · [ADSP 接收中断和 IMU 首次出样](progress/motion-05.md)
- [PLQ110 加速度计与陀螺仪 HID 桥接](progress/motion-06.md)
- [PLQ110 MXG4300 磁力计](progress/motion-07.md)
- [PLQ110 运动样本队列与 SSC 时间戳](progress/motion-08.md)
- [PLQ110 CoreMotion 与原生 locationd 启动](progress/motion-09.md)
- [PLQ110 六轴融合与运动 HID 配置](progress/motion-10.md)
- [PLQ110 设备方向输入](progress/motion-11.md)
- [PLQ110 方向锁与磁场基线](progress/motion-12.md)
- [PLQ110 MXG4300 动态磁场校准](progress/motion-13.md)
- [PLQ110 原生航向与 SSC 九轴姿态](progress/motion-14.md)
- [PLQ110 SSC 原生航向桥接](progress/motion-15.md)
- [PLQ110 定位服务设置页卡死](progress/motion-16.md)
- [PLQ110 定位服务的同步 XPC 等待](progress/motion-17.md)
- [PLQ110 定位请求的服务端等待](progress/motion-18.md)
- [PLQ110 定位请求的 workloop 与写入错误](progress/motion-19.md)
- [PLQ110 定位请求复现与采样审计](progress/motion-20.md)
- [PLQ110 定位服务 workloop 持有线程](progress/motion-21.md)
- [PLQ110 定位服务 Mach 接收端与启动配置审计](progress/motion-22.md)
- [PLQ110 定位服务 Mach 生命周期采集](progress/motion-23.md)
- [PLQ110 定位服务 Mach 发送阻塞](progress/motion-24.md)
- [AA605 面板关屏与唤醒取证](analysis/aa605-panel-power.md)
- [功能待办](backlog/README.md)

## 2. 使用、开发与设备操作

- [体验说明](user-guide.md)
- [开发指南](development.md)
- [构建环境](../docker/README.md)

## 3. 存储、引导与图形

- [板级设备与 bring-up 记录](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/README.md)
- [iOS 26 移植过程](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/docs/porting/ace6-ios26.md)
- [UFS 与 APFS](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/ufs/README.md)
- [Direct Metal](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/gpu/direct-metal/README.md)
- [图形故障分析与性能记录](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/gpu/direct-metal/PERFORMANCE.md)
- [TrollStore 和 USB IPA 传输](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/ipa/README.md)
