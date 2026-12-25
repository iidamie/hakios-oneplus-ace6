# Ace 6 文档

## 1. 当前进展

- [真机验证范围](progress/ace6-status.md)
- [源码迁移与宿主回归](progress/source-migration.md)
- [ADSP PAS 关停调查与历次试验](progress/adsp-pas-shutdown.md)
- [interactive-22 用户态图形与 DPU 优化](progress/interactive-22.md)
- [interactive-23 发帧阻塞、GPU 尾延迟与 DPU 图层合成](progress/interactive-23.md)
- [interactive-24 纹理回读与 DPU 单侧合成](progress/interactive-24.md)
- [interactive-25 GPU 完成中断与 Metal 写入跟踪](progress/interactive-25.md)
- [DPU 原生 RGB10 前景合成](progress/dpu-composition-01.md)
- [PMIH010X 触感驱动](progress/haptics-01.md)
- [PLQ110 内置麦克风链路](analysis/microphone-01.md)
- [PLQ110 手电筒](progress/torch-01.md)
- [PLQ110 SSC 传输与启动](progress/motion-01.md) · [FastRPC](progress/motion-02.md) · [注册表 RFS](progress/motion-03.md) · [反向调用](progress/motion-04.md) · [LPASS 门铃](progress/motion-05.md)
- [PLQ110 ADSP 公共层与驱动生命周期](progress/adsp-01.md)
- [Ace 6 源码命名与 System03 兼容接口](progress/namespace-01.md)
- [PLQ110 原始 CoreMotion 样本](progress/motion-09.md) · [IMU 桥接](progress/motion-06.md) · [磁力计](progress/motion-07.md) · [历史队列与时间戳](progress/motion-08.md)
- [PLQ110 六轴融合](progress/motion-10.md)
- [PLQ110 设备方向与 Safari 自动旋转](progress/motion-11.md) · [方向锁与磁场基线](progress/motion-12.md)
- [PLQ110 磁场校准](progress/motion-13.md) · [SSC 九轴姿态与定位待解决问题](progress/motion-14.md)
- [PLQ110 环境光、接近与 AA605 自动亮度](progress/environment-14.md)
- [APFS 冷用户页写入修复](analysis/apfs-cold-page-copy.md)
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
