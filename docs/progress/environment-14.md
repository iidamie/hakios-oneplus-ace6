# PLQ110 环境光、接近与 AA605 自动亮度

## 正式集成

PLQ110 通过 ADSP FastRPC 和 SSC 读取前置 TCS3720 环境光与接近状态。内核保留浮点照度和接近边沿，BackBoard 的 HID 桥用实际注册表 ID 绑定内核光感节点，CoreBrightness 随后从内置传感器获取照度。AA605 背光驱动使用原厂 Apollo 映射转换亮度。

内置 ALS 首次就绪时，AA605 配置库把当前显示亮度因子交给 CoreBrightness，并在原配置为 60 秒时通过原生 `ALSInternalSettings` 将最大下降时长参数设为 16 秒。CoreBrightness 继续计算每次渐变的实际时长和目标，并处理接近遮挡保护。配置库仅在环境传感器启用的 23G90 BackBoard 加载。发布构建清除基础辅助卷残留的固定手势脚本和采样程序，只有显式选择时才重新加入。

## 验证

| 范围 | 结果 |
| --- | --- |
| PLQ110 / iOS 23G90 真机 | environment-13 的 RAM 载荷读回 16 秒参数。一次普通变暗中，低照度至可信更新约 1.06 秒，首条面板写入约 24 毫秒，84.35 → 6.51 nits 渐变耗时 6.90 秒。恢复光照时变亮渐变为 2.50 秒。接近遮挡时可信照度保持，解除后约 3.09 秒恢复更新。接近熄屏与恢复已有此前真机结果。 |
| 正式源码宿主回归 | 通过 SSC 协议、历史缓冲、FastRPC、环境与运动 HID、ALS 注册、普通输入和自动亮度首次就绪回归。背光 71 项、DCS 13 项通过。 |
| 正式构建 | 96 个内核编译单元全部通过并完成链接。正式入口复用已部署的 System03，生成辅助 APFS 与 XNUP，回读验证注册表、自动亮度库、BackBoard 注册和启动参数。 |

按本轮验收安排，沿用 environment-13 的真机结果。本轮正式二进制完成宿主和构建验证。小幅照度变化、仅触控遮挡、关闭自动亮度及手动滑块切换尚无本轮独立真机结果，强光高亮仍待接入。[environment-13 真机记录](https://github.com/iidamie/hakios-oneplus-ace6/blob/1707da41b33f6397090767ad8482ccb4d00f5bba/docs/progress/environment-13.md)
