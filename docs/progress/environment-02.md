# PLQ110 前置光感与自动亮度开关

## 故障与根因

PLQ110 在 23G90 的「辅助功能 → 显示与文字大小」缺少自动亮度开关。上一轮单独确认了接近熄屏与恢复。

- 原厂 Android 枚举前置 TCS3720 `wise_rgb`，另有独立的 STK37600 后置光感。PLQ110 的原厂传感器列表没有旧驱动订阅的 `ambient_light`。前置高 PWM 光感 HAL 从 `wise_rgb` 标准数据事件的 `data[9]` 读取补偿后照度。
- 23G90 的设置页由 MobileGestalt 的 `ambient-light-sensor` 能力控制。该查询在内核 IOService 平面用 `IOPropertyMatch` 查找 `PrimaryUsagePage=0xff00`、`PrimaryUsage=4`。Ace 6 上一轮的 ALS 仅有用户态虚拟 HID 接入。CoreBrightness 通过 HID 客户端匹配同一 usage，并从类型 12 的环境光事件读取 `0xc000b` 照度字段。

## 修改

SSC 显式使用 `default_only=false` 查找 `wise_rgb`，根据固件声明的 stream type 和速率订阅，保留照度的 binary32 精度。首个可靠样本后发布对应的内核 IOService，换源或服务离线后撤销。虚拟 HID 标记为内置屏幕传感器，注册或派发失败可在后续更新重试。亮度策略由 CoreBrightness 负责。

K90 提供首样本后创建 HID 服务及事件字段的参考。NX789J 提供查询流类型并选择 SSC 配置消息的参考。PLQ110 采用自己前置传感器的照度字段。[Qualcomm SUID 协议](https://github.com/qualcomm/sensinghub/blob/32d44975332769f62cd6ce068a4a3add66f324e3/apis/proto/sns_suid.proto) · [K90 HID](https://github.com/iola1999/hackios-xnu-userland/blob/59b3bdde7aea556b401a0c230d8cf8a411ec2535/userland/src/services/input26_service.c) · [NX789J SSC](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/983e37628dbc24e7e64622d621de0b0daad4566b/patches/xnu-12377/added/bsd/dev/redwood_sensors.c)

## 验证

- 宿主回归通过。覆盖 SSC 属性、光感事件解析、连续流和按变化上报选择、环境读数与接近队列、HID 注册失败后的重试和重复事件抑制，以及内核 IOService 的匹配属性、错误清理与重复启停。
- 23G90 完整内核构建及 RAM 载荷回读通过，复用 `environment-01` 的 System03、Boot、Stage1、Wi-Fi 和实际启动参数。
- PLQ110 单次 RAM 启动后 USB 双向校验通过。SSC 声明按变化上报，消息 514 获确认，首个可靠照度约 94.5 lux。真机 IORegistry 匹配结果和 MobileGestalt 能力均为真，HID 注册成功并派发首个 ALS 事件。接近 HID 也收到了首个事件。
- 用户确认自动亮度开关已出现，开启后亮度未随环境光变化。控制台出现的两次后续面板亮度变更由用户手动调节触发。自动亮度闭环尚未通过真机验收。
- CoreBrightness 只读探针连当前亮度也未读到，因此其返回值不能证明原生消费者是否收到 ALS。现有日志确认首个有效样本完成 HID 派发，尚未记录后续照度变化。
- 离线核对 23G90 的 `CBABModuleiOS`。首个 ALS 服务通过 usage 检查后，还需用该 HID 服务的 registry ID 反查已注册的 IOService，才能初始化 AABC。当前虚拟 HID 和内核 SSC 光感节点分别注册，未传递彼此的 ID。下一轮核对真机 ID 回查、连续照度及 HID 派发。
