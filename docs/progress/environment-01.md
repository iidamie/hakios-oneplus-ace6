# environment-01 · PLQ110 环境光与接近传感器

## 驱动

PLQ110 原厂 Android 枚举前置 TCS3720 和后置 STK37600。现有 PLQ110 SSC 注册表包包含 `default_sensors.ambient_light`、`default_sensors.proximity`、TCS3720 板级配置和前置校准组。复用运动传感器使用的 ADSP FastRPC、QRTR 和 SSC 生命周期。只订阅 `ambient_light` 和 `proximity` 的默认 SUID。实际提供照度的 SSC 实例和 Apple 消费端仍待 23G90 真机核对。

环境光与接近数据走独立的读取及阻塞等待接口。有效的零照度和远态都有独立的样本时间戳。订阅确认前暂存首个 on-change 读数，换源、关闭和 SSC 下线时清空缓存。近远事件保留顺序。接近服务依据 iOS 的 `DetectionMode` 请求开启或关闭 SSC 订阅。光感按 K90 的浮点照度字段上报，由系统负责自动亮度。接近服务沿用屏幕顶部的 `Placement=1`。NX789J 的按需订阅用作电源流程参考，其屏下光感补偿属于不同的面板。 [Qualcomm 标准事件](https://github.com/qualcomm/sensinghub/blob/32d44975332769f62cd6ce068a4a3add66f324e3/apis/proto/sns_std_sensor.proto) · [Qualcomm 接近事件](https://github.com/qualcomm/sensinghub/blob/32d44975332769f62cd6ce068a4a3add66f324e3/apis/proto/sns_proximity.proto) · [K90 SSC](https://github.com/iola1999/hackios-xnu-kernel/blob/0c10650e8460191e4c98ab99f3ff3e295a537a00/xnu/files/bsd/dev/annibale/annibale_sensors_ssc.inc) · [K90 HID](https://github.com/iola1999/hackios-xnu-userland/blob/1030abf4bb3e973f25041468685365b0daa25b13/userland/src/services/input26_service.c) · [NX789J SSC](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/983e37628dbc24e7e64622d621de0b0daad4566b/patches/xnu-12377/added/bsd/dev/redwood_sensors.c)

## 验证

- Clang 和 GCC 启用 ASan、UBSan 后通过 SSC 协议及队列回归。用例覆盖有效零照度、非有限值、负照度、缺少必要字段、近远顺序、缓冲区覆盖和失效后的重新出样。
- 用户态通过 HID 事件、触控与运动回归。核对浮点照度、接近位掩码及没有可靠样本时的返回行为。完整 23G90 内核和 arm64e HID 桥构建通过。
- 候选载荷通过辅助卷 APFS 和 XNUP 回读。显式加入辅助卷 `etc/ace6-environment`，复用 System03、Boot、Stage1、固件、PLQ110 Wi-Fi 对象及完整启动参数。保留五指手动返回。

## PLQ110 / 23G90 真机结果

- 使用现有 `environment-01` 载荷启动。USB 双向各 65,536 字节校验通过，控制台记录到 Wi-Fi 关联。
- 用户实测接近触发熄屏，移开后恢复亮屏。订阅停用后的资源回收仍待验证。
- 23G90 设置未显示「自动亮度」开关，自动亮度未通过验收。本轮未做遮挡与补光的亮度对照。
- 94 份控制台快照未捕获环境光首样本、HID 首次派发或 CoreBrightness 接收照度的证据。源码中，环境光 HID 服务收到首个有效 SSC 样本后才注册。下一步沿 SSC 出样、HID 注册与派发、CoreBrightness 匹配核对，定位开关缺失的原因。
- 定时返回关闭。测试结束后通过 ADB 确认 PLQ110 已返回 Android 并完成启动。
