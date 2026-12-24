# PLQ110 六轴融合与运动 HID 配置

## 实现

- 在现有 SSC 批次读取线程内融合加速度和角速度。用两路共享的 19.2 MHz SSC QTimer 配对，在陀螺仪采样点对相邻加速度帧插值，使用陀螺仪的实际采样间隔积分。超过允许间隔或检测到数据不连续时重新建立姿态，保留报文序号和 Mach 时间戳的单调性。
- 按 23G90 契约生成 `0xff0c/5` 的 52 字节 type-3 HID 报文，包含四元数、角速度和用户加速度。虚拟 HID 服务支持主动派发和读取最近样本，通过 `ReportInterval` 节流。融合由辅助卷中的 `/hakios/etc/ace6-motion-fusion` 显式启用。
- 将运动服务的固定注册属性与动态配置信息分别保存，写入和回读动态属性时使用同一把锁。`ReportInterval` 由派发线程直接读取。固定属性拒绝改值，沿用已验证的原始 HID usage 和样本单位。

融合计算和报文参考 K90，虚拟 HID 接入参考 NX789J。K90 的内核 SPU provider、插件与注册表映射是其完整接入的一部分，本轮验证的是 Ace 6 当前虚拟服务路径。[K90 融合接口](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/b3b1e9e/docs/plan/2026-12-21-p14-device-motion-provider-design.md) · [NX789J 传感器桥接](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/27f726f/scripts/userland/build_sensors_bridge_t114.py)

## 构建和测试

- `test-motion-hid.py` 通过，覆盖 SSC 帧配对、type-3 报文、90° 旋转积分、断流重置、派发节流和旧 ioctl 兼容。`test-input.py` 通过，覆盖原有触摸、按键和唤醒路径。
- arm64e 输入桥接库编译通过。RAM 候选复用 motion-09 的 System03、内核、Boot、Stage1、固件和 Wi-Fi 对象，辅助卷和 XNUP 回读通过。

首版在 Stage1 追加常驻启动参数后超过 XNU 的 1023 字符限制，启动器在进入内核前停止。修订载荷通过辅助卷标记启用融合，沿用 motion-09 的完整 cmdline，成功启动。

## PLQ110 真机结果

iOS 26.2（23G90）上通过公开 `CMMotionManager` 采样。融合使用 `XArbitraryZVertical`。各采样窗口约 12 秒。

| 场景 | 加速度计 | 陀螺仪 | 磁力计 | 六轴融合 |
| --- | ---: | ---: | ---: | ---: |
| 后台轮询 | 72 | 71 | 60 | 未订阅 |
| 前台轮询 | 72 | 72 | 60 | 71 |
| 前台回调 | 117 | 117 | 60 | 117 |

各窗口均无无效值、时间戳倒退或 API 错误。融合探针核对了四元数和重力向量的模长，以及角速度和用户加速度各分量的有限性。前台采样完成后卸载成功，三次 `locationd` 进程检查结果一致。USB 双向各 65,536 字节校验通过，记录了 Wi-Fi 关联、音频 ADSP/GPR 就绪、A830 注册、DPU 首帧和 Iris 节点。

## 待验证

前台探针记录到初始竖屏。系统方向锁定、Safari 自动横屏、真机已知角度转动和磁航向参考系仍待验证。融合目前保留在显式启用的开发载荷中。
