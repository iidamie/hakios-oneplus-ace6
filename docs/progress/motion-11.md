# PLQ110 设备方向输入

## 问题与修复

motion-10 的 PLQ110 真机在方向锁关闭后由竖持转横持，界面保持竖屏。原轮的探针只记录了初始界面方向，公开 CoreMotion 的四路采样均通过。

PLQ110 通过 SSC 读取 IMU。`ace6_motion=1` 启用批次读取与运动 HID 服务，旧方向线程仍依赖直连 IMU 的 `hw.sensors.hid` 和 `hw.sensors.orientation`。内核保留了这些 sysctl 的定义，PLQ110 的 SSC 数据并不更新它们。原来的 SSC 输入桥交付加速度计、陀螺仪、磁力计和融合数据，缺少向 BackBoard 递交设备方向的路径。

- 将上游方向检测器接入同一个 SSC 读取线程，使用已转换到设备坐标的加速度和批次时间戳。保留对角线迟滞和重力范围检查，断流时清除旧姿态，每批次最多递交一次最新方向。
- 通过 `BKHIDSystemInterface` 的设备方向回调将检测结果交给 BackBoard。界面方向锁和应用支持的方向由 iOS 自身处理。参考 NX789J 在 23G90 上使用的回调，以及 K90 对独立方向 HID 服务和 SPU provider 的验证记录。[NX789J 方向接入](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/27f726f/scripts/userland/build_sensors_bridge_t114.py) · [K90 运动服务与自动旋转](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/b3b1e9e/docs/progress/2026-12-21-sensors-motion-hid.md)

## 验证

- `test-input.py` 和 `test-motion-hid.py` 通过，覆盖 SSC 与旧输入路径的初始化、方向接收端未就绪时重试、竖屏、左右横屏、过期样本和断流，以及既有 HID、六轴融合、触控和按键回归。
- arm64e 输入桥编译通过。RAM 载荷复用 motion-10 的 System03、内核、Boot、Stage1、Wi-Fi 对象、固件及完整启动参数。辅助卷和 XNUP 回读确认载荷仅替换输入桥。

## PLQ110 真机结果

iOS 26.2（23G90）上手动转动设备。BackBoard 收到两种横持方向，UIKit 前台场景记录为 `1 → 3 → 1 → 4 → 1 → 4 → 1`，覆盖左右横屏和回正。

| CoreMotion 场景 | 加速度计 | 陀螺仪 | 磁力计 | 六轴融合 |
| --- | ---: | ---: | ---: | ---: |
| 后台轮询 | 64 | 63 | 55 | 未订阅 |
| 前台轮询 | 71 | 71 | 60 | 70 |
| 前台回调 | 118 | 118 | 60 | 118 |

各窗口均无无效样本、逆序时间戳或 API 错误。`backboardd`、SpringBoard 和 `locationd` 在本轮探针窗口分别只观察到一个 PID。探针卸载成功，USB 双向各 65,536 字节校验通过。日志确认了 Wi-Fi 关联、音频 ADSP/GPR 就绪、A830 注册、DPU 首帧及 Iris 节点。

用户在同一真机轮次手动验证 Safari 可以向左右自动横屏。随后通过 ADB 确认 Android 启动完成。控制中心方向锁的拦截行为和此次返回的触发方式待确认。
