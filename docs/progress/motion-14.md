# PLQ110 原生航向与 SSC 九轴姿态

## PLQ110 真机结果

iOS 26.2（23G90）沿用 motion-13 的内核、输入桥、System03、Wi-Fi 对象、Boot、Stage1、固件及完整启动参数。RAM 载荷更新了本地探针，并添加仅转发定位服务既有日志的诊断库。APFS 与 XNUP 回读确认其余内容一致。

- 原始磁场、`startUpdatingHeading`、授权状态读取、磁北参考系订阅及停止调用均正常返回。前台探针完整完成 55 秒采集并卸载。同一窗口收到 55 条原始磁场向量、0 条 `CLHeading` 和 0 条磁北参考系 `CMDeviceMotion` 样本。探针记录到定位授权为拒绝，尚未完成授权对照。
- `mag_cal` 达到三级精度。探针取得 50 组带有效校准的配对样本。四路前台 CoreMotion 轮询和回调均出样，无无效值、逆序时间戳或 API 错误。设备左右横屏及回正均见于日志。USB 双向各 65,536 字节校验通过，Wi-Fi、DPU、GPU、音频和 Iris 启动检查通过。
- `locationd` 在三次检查中 PID 一致，日志显示其登记 `0xff0c/8`。HID 启动日志在航向窗口前用完转发配额，首次采集未观察到实际启动的航向实例。五指返回后通过 ADB 确认 Android 完成启动。

## 23G90 航向接口

在本地 23G90 的 `locationd` 中，`CLCompass7` 将 HID vendor-defined payload 按首字节选型，并校验对应的长度。类型 1 至 4 的长度依次为 5、100、52、52 字节。类型 2 更新罗盘报文，进入 `populateMotionType` 后从报文读取四元数、磁场及偏置、航向和误差。状态字的 bit 8 参与航向通知门控。该构建的报文长度与官方上游在另一构建记录的 108 字节有差异。[HakiOS 官方航向说明](https://github.com/oosexgang/hakios-xnu-kernel/blob/af2c28996adea7dabcc63fe323a8170e1e8b9dd3/components/location/inject_locationd_gnss.c#L105-L122)

## SSC 九轴姿态接入

PLQ110 原厂注册表包含 `rotv`。内核使用既有 SSC 查找、订阅、时间戳映射和服务生命周期管理，读取传感器中枢融合的 East-North-Up 至设备坐标的 XYZW 四元数。`ACE6_SENSORS_GET_ROTV_V1` 返回原始系数位模式、SSC 时间戳、投影 AP 时间及状态。需同时指定 `ace6_motion=1 ace6_mag=3`，原有三路样本 ABI 和原始 HID 交付保持兼容。[Qualcomm ROTV 协议](https://github.com/qualcomm/sensinghub/blob/32d44975332769f62cd6ce068a4a3add66f324e3/apis/proto/sns_rotv.proto)

新增内核代码通过 SSC 协议和历史队列的 ASan/UBSan 宿主回归。首次九轴候选在内核启动前触发加载器的 1023 字节启动参数限制，随后确认 Android 恢复。修订候选复用 `ace6_mag` 参数的同长度档位。

## motion-14-r2 真机回归

完整内核 93 个编译单元通过并链接。PLQ110 运行 iOS 26.2（23G90），复用 System03 和已验证的 Wi-Fi 对象。一次启动采到 131 条 `rotv` 快照，覆盖 131.323 秒，序号从 360 至 1006。每条快照的序号、SSC 时间戳和投影 AP 时间均严格递增，可靠性均为 3，四元数模长记录到五位小数均为 1.00000。另取得 33 条校准更新和 131 组经校准的磁场样本。

| 前台 CoreMotion | 加速度计 | 陀螺仪 | 磁力计 | 六轴姿态 |
| --- | ---: | ---: | ---: | ---: |
| 轮询 | 123 | 119 | 111 | 117 |
| 回调 | 118 | 118 | 111 | 118 |

四路均无无效样本、逆序时间戳或 API 错误。USB 双向各 65,536 字节校验通过，Wi-Fi 关联、音频、GPU、DPU 及 Iris 启动检查通过。BackBoard 报告左右横持，探针只观测到 UIKit 竖屏。两侧横屏的 Safari 实测见 motion-11。本轮通过五指返回后，ADB 确认 Android 完成启动。

航向探针在 `CLLocationManager` 创建返回后停止主线程心跳，进程仍在，后台 SSC 继续出样。最后一条心跳和超时之间未记录到授权状态或航向结果。设置 delegate、设置 `headingFilter` 和首次同步读授权状态位于同一日志区间，具体阻塞调用待确认。探针超时后卸载成功。系统航向及磁北参考系尚未验收。

现有四元数与磁场可用于离线核对坐标约定。同一探针采集轮次的 131 对样本中，按 Hamilton 公式以固件 XYZW 旋转设备轴上的校准磁场，东向分量绝对值中位数为 1.41 µT，130 对的北向分量为正。以共轭旋转时两项分别是 18.20 µT 和 20 对。这组对照支持前者用于设备到 ENU 的坐标变换，样本采集轮次相同仍可能有传感器采样时间差，绝对航向误差需要基准对照。原厂 Android 的 10 条 Oplus Rotation Vector 可见记录中，角度精度均标为 `-1`。SSC 可靠性等级及原厂这组数据均无法提供 iOS 所需的角度误差。

## 发布范围与待解决问题

已在 PLQ110 的 23G90 上验收 SSC 动态磁场校准与九轴四元数读取。硬件校准的绝对精度、系统指南针和磁北参考系仍待验收。定位服务在「隐私与安全性」中未显示，经设置搜索打开时设置应用可卡住，指南针的授权入口也未通过。定位服务和 FairPlay 专项已暂停。

真机验收使用配有 PLQ110 原厂 SSC 注册表的 System03 RAM 载荷。已验证的运动路径沿用 `ace6_motion=1`，磁场、动态校准和九轴快照分别由 `ace6_mag=1`、`2` 和 `3` 选择。六轴 HID 在验收载荷中使用 `/hakios/etc/ace6-motion-fusion` 启用。通用打包入口自动打入 SSC 注册表与默认启用整套运动链路的工作仍待验收。
