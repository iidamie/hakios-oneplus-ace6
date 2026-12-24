# PLQ110 CoreMotion 与原生 locationd 启动

## 发现与修复

motion-08 修订载荷已经验证 SSC 队列、Mach 时间戳和 HID 派发。本轮在同一内核上复现了三路 CoreMotion 零样本。后台探针采样结束后卡在关闭流程，首轮未进入前台测试。

实际启动的 RAM 辅助卷与 System03 的 launchd 缓存都缺少 `com.apple.locationd`。System03 中的 `/usr/libexec/locationd` 与原始 23G90 可执行文件逐字节一致。UFS 打包入口在可执行文件存在且启动项缺失时，将原始 23G90 启动项补入辅助卷，沿用其 Mach 服务和启动配置。已提供该服务时，沿用现有启动项。

K90 在前台应用中分别验证原始 accel/gyro 与融合 `CMDeviceMotion`。此轮借鉴这个验收入口，使用公开 `CMMotionManager` 比较后台轮询、前台轮询和前台回调。NX789J 的融合与定位实现属于另一条链路，本轮核查范围是原始样本交付。[K90 验收记录](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/b3b1e9e/docs/progress/2026-12-21-sensors-motion-hid.md) · [NX789J](https://github.com/GIT-LINCC/nx789j-hakios-ios26)

## 验证

- 宿主使用实际 System03 检查生产 UFS 打包入口，核对输出缓存以及已有启动项时的处理。
- 真机载荷复用 motion-08 修订版内核、System03、Boot、Stage1、固件、Wi-Fi 对象和原有 cmdline。APFS 与 XNUP 回读通过。探针和原始日志保存在本地。

PLQ110 运行 iOS 26.2（23G90）。下表为公开 `CMMotionManager` API 在各约 12 秒窗口收到的新样本数。

| 场景 | 加速度计 | 陀螺仪 | 磁力计 |
| --- | ---: | ---: | ---: |
| 缺少 `locationd` 启动项，后台轮询 | 0 | 0 | 0 |
| 恢复启动项，后台轮询 | 71 | 71 | 61 |
| 正式 HID 桥接库，后台轮询 | 69 | 69 | 58 |
| 正式 HID 桥接库，前台轮询 | 71 | 71 | 60 |
| 正式 HID 桥接库，前台回调 | 118 | 118 | 60 |

恢复启动项后，各采样窗口均无无效值、时间戳倒退或 API 错误，后台探针正常退出。最终载荷使用正式 HID 桥接库，App 从场景激活持续运行到采样完成，卸载命令返回成功。

最终载荷通过 USB 双向各 65,536 字节校验。日志确认三路 HID 首事件、Wi-Fi 关联、音频 ADSP/GPR 就绪、A830 注册、DPU 首帧和 Iris 节点创建。采样窗口未见内核 panic。

## 待验证

本轮确认缺失的 `locationd` 启动项会导致此次复现中的三路原始样本交付失败。此前其他间歇性零样本是否同源仍待核实。最终启动在两次采样前观察点之间出现 `locationd` PID 变化，前台测试开始与结束时 PID 一致，变化原因待核对。融合 `CMDeviceMotion`、姿态和自动旋转仍待验证。
