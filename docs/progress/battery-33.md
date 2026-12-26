# battery-33 · PLQ110 USB-C 温控保护状态机

在 `battery-32` 双路 ADC 采样上接入 PLQ110 原厂低电流温控判断。该轮只完善独立采样和保护资格状态，`ace6_battmgr=6` 继续只读，不下发充电器 SET。

## 原厂依据

- PLQ110 实机运行设备树的 `oplus,mms_wired` 节点启用 USB 温度保护 v2，并列出低电流过热阈值 57 °C、+7 °C 电池相对温升、12 °C 接口温差、3 °C 快速升温复核和左右独立三票降流及恢复阈值。对应内核源码使用 50 ms 正常采样、5 ms 连续确认和 2 秒过热恢复采样。
- 快速升温路径按左右 NTC 各自记录基线。左右都低于 40 °C 时使用 10 次窗口，其他情况使用 30 次窗口。达到基线以上 3 °C 后进行同侧复核。
- 原厂把低 VBUS 下 3000 ms 监控间隔建立在充电器输入电压和两路热敏电压共同判断上。本轮没有以热敏电压单独代替 VBUS 条件，正常温控仍每 50 ms 采样。
- 温控降流按左右独立累计。任一侧取得三次升温票就进入降流，两侧都取得三次恢复票才退出。降温触发点为 NTC 54 °C 或电池温度以上 12 °C。恢复点为 NTC 不高于 48 °C 且温差不高于 6 °C。
- OnePlus 的 3000 mA 温控档位转成 VOOC／UFCS 专用档位，不能解释成 SDP 电流值。本轮没有从它推导任意 SDP 降流值。
- 100 °C 是原厂过热确认排除值。此实现同时把 ADC 错误、越表值、陈旧样本及缺失电池温度从安全资格中排除。拔插、GLINK 事件和温度回到阈值以下都不会单独解除过热锁存。

参考 [PLQ110 有线充电温控实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/mms/oplus_mms_wired.c)、[PLQ110 充电规格头文件](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/op_charge.h) 和 `device-info/battery-06-stock/stock-live.dts`。

## 实现

- 在 ADC 独立 thread call 上实现正常 50 ms 轮询、5 ms 同侧确认、30／10 次快速升温窗口和 2 秒恢复观测。复用真实 `855` NTC 温度和新鲜 SN28 电池温度。
- GLINK 普通 USB 通知、charger 状态查询失败和通道超时重开不会中断独立温度监控。已确认的断开、非 SDP 类型、反向供电角色及致命 PMIC 错误会取消当前采样。任何不完整或越界热敏数据都会保持连接器不安全。
- `connector_safe` 现在要求双路样本新鲜有效，且没有进行中的过热确认、温控降流、过热锁存或恢复阶段。既有 SDP 计划因此继续阻止未完整验证的实际充电。
- 过热后按原厂 2 秒节拍记录低于 55 °C 的恢复观察和 30 次上限，但保留锁存。当前尚未接入 Type-C CC 事件、挂起充电、PM8550VS 放电 GPIO、硬件读回或恢复动作。本轮没有启用实际充电。

## 验证

- Clang 与 GCC ASan／UBSan 宿主回归覆盖双路 ADC、温控三票滞回、同侧过热复核、相对温升、冷暖快速升温窗口的基线轮换、无效或陈旧样本以及过热锁存。
- 既有电池、SN28、PMIC、IOKit、SMC、cmdline 回归通过。23G90 XNU 完成 102／102 个编译单元构建和链接。
- 未生成 XNUP、未启动 Darwin、未操作充电设置，也未进行真机温控或实际充电验收。下一阶段仍需实现原厂 Type-C 检测、挂起和放电顺序、有效读回、CC 驱动的恢复链路后，再统一验证 SDP 限流及输出使能。
