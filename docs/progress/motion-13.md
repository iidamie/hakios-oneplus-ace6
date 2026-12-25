# PLQ110 MXG4300 动态磁场校准

## 实现

PLQ110 原厂 SSC 注册表为 MXG4300 提供工厂参数和板级轴向，动态校准由独立的 `mag_cal` 服务发布。内核通过 SSC 查找默认提供者，以 514 请求启用 on-change 订阅，解析 1022 的偏置、缩放、矩阵、校准状态和可选 ID。物理 `mag` 样本的状态独立于校准状态。[Qualcomm 校准事件](https://github.com/qualcomm/sensinghub/blob/32d44975332769f62cd6ce068a4a3add66f324e3/apis/proto/sns_cal.proto) · [mag_cal 传感器协议](https://github.com/qualcomm/sensinghub/blob/32d44975332769f62cd6ce068a4a3add66f324e3/apis/proto/sns_mag_cal.proto)

- 配置应答前收到的首条事件在应答成功后发布。SSC 服务离线或提供者变更时清除校准及暂存事件。原始磁场与校准快照在同一锁内读出，并保留两者的 SSC 时间戳。
- 校准通道由 `ace6_mag=2` 显式启用。现有磁力计 HID 和 CoreMotion 原始向量继续沿用原始数据。探针在用户态按 `matrix × (raw .* scale − bias)` 核对有效校准，统计原始与修正模长。

## 验证

- SSC 协议和历史队列测试通过 ASan/UBSan。协议回归覆盖空配置请求、两种 protobuf 数组编码、状态与长度校验及非有限系数。完整内核的 93 个编译单元通过并链接，arm64e 探针通过编译。
- 本地 RAM 载荷复用 motion-12 的 System03、Boot、Stage1、输入桥、Wi-Fi 和固件。APFS 和 XNUP 回读确认仅更换内核、探针及磁力计开关值。

PLQ110 运行 iOS 26.2（23G90）。`mag_cal` 配置成功，报告过 0 至 3 级校准状态。本次六组有效校准快照提供动态偏置。130 组按 SSC 时间戳匹配的诊断向量中，原始模长为 130.33–234.52 µT，中位数 204.87 µT。修正后为 50.19–79.02 µT，中位数 59.07 µT。该对照验证了固件系数可读且能消除主要偏置，绝对磁场与航向精度仍待标定。

| CoreMotion 场景 | 加速度计 | 陀螺仪 | 磁力计 | 六轴融合 |
| --- | ---: | ---: | ---: | ---: |
| 后台轮询 | 128 | 125 | 103 | 未订阅 |
| 前台轮询 | 122 | 122 | 111 | 117 |
| 前台回调 | 118 | 118 | 112 | 118 |

各场景未见无效样本、逆序时间戳或 API 错误。USB 双向各 65,536 字节校验通过。Wi-Fi 关联、A830 注册、DPU 首帧、音频 ADSP/GPR 和 Iris 节点均见于日志。

方向锁窗口内，前台第一次回到应用后，BackBoard 报告横持，UIKit 保持竖屏。第二次回到应用后，UIKit 进入横屏并在回正时恢复竖屏。控制中心开关的实际状态仍待现场确认。

## 系统航向

23G90 的 `locationd` 含原始传感器路径 `CLCompass6` 和 AOP 路径 `CLCompass7`。官方上游在另一系统构建中记录了 AOP 航向依赖独立的融合报告。Ace 6 当前已验收六轴报告和原始磁场，仍需在 23G90 上确认原生航向选择的路径及其输入。[HakiOS 官方航向实现说明](https://github.com/oosexgang/hakios-xnu-kernel/blob/af2c28996adea7dabcc63fe323a8170e1e8b9dd3/components/location/inject_locationd_gnss.c#L105-L122)

本轮前台探针报告航向可用，随后未打出磁场窗口的结束标记。后台 SSC 继续出样，`locationd` 三次检查处于同一 PID，运行器超时后卸载探针成功。此次航向窗口的回调数和磁北参考系结果无效。后续在 `startUpdatingHeading`、授权状态读取和磁北参考系订阅前后分别记录进度，核对具体未返回的调用。
