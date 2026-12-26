# battery-09 · PLQ110 USB 供电状态切换延迟

## 根因

battery-08 插回 USB 后，日志中 PMIC 先恢复在线，之后的一笔 IOPS 读取仍显示电池供电，直到 SN28 发布下一份样本才恢复外部供电。路径有两个独立等待：PMIC 约每两秒开始一轮查询，SN28 约每五秒读取一次 USB 快照并向 IOKit 发布。两段等待会叠加。[battery-08 记录](battery-08.md)

## 修复

按 OnePlus 原厂协议，在 SN28 模式的 PMIC GLINK 通道订阅通知。收到 USB、Type-C、插拔或 BC1.2 事件时，提前进行原有的 GET 确认。USB 在线状态变化后唤醒 SN28 线程，由同一线程更新原生电源属性。序号在等待建立后再核对一次，以处理更新和进入睡眠并发的情况。原有的定时查询及采样继续提供无通知时的状态刷新。供电存在与实际充电仍分别表达。[原厂通知结构](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.h) · [原厂通知接收](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

## 验证

Clang 和 GCC ASan/UBSan 通过 PMIC GET、通知分片、通道关闭和订阅状态复位、SN28、GENI 和电源驱动测试。完整 23G90 内核编译并链接 100 个单元。RAM 载荷沿用原 System03、Boot、Stage1、Wi-Fi 资源和实际启动参数。辅助卷临时加入只读观测程序，每 100 ms 读取一次 IORegistry 和 IOPS，仅记录状态变化。

PLQ110 / 23G90 通过 USB 双向各 65,536 字节校验。插回 USB 后，首条保留的 PMIC 通知在 93.451 秒，最后一条在 94.986 秒。PMIC 确认在线为 94.995 秒，内核完成发布为 95.006 秒，观测程序在 95.062 秒首次看到 IORegistry 和 IOPS 均切到外部供电。PMIC 在线确认到内核发布为 11 毫秒，到观测为 67 毫秒。首条保留的通知到观测为 1.611 秒。这些时间戳未记录物理插入时刻。

冷启动还观测到一次内核发布后约 5.14 秒才取得下一笔在线观测，间隔内缺少观测程序的采样证据。该数据不能用于判断 powerd 自身的延迟。原厂插件中断路径查询 USB_IN_STATUS，和当前 USB_ONLINE 的语义不同。它可用于后续核对固件从端口事件到可用供电之间的时间。

本轮只完整取得插回后的时序。拔线后 USB 采集通道断开，115 份控制台快照缺少本次拔线对应的离线时间戳，回到 Android 后也未取得退出日志。已确认 Android 启动完成，原厂 SN28Z729 驱动重新绑定。开发提交移除了逐通知及发布打点，真机时间戳来自带本地观测程序的载荷。拔线延迟仍待验收，实际充电状态仍为未知。
