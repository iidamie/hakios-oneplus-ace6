# battery-23 · 双电芯 Qmax 与电池健康输入

PLQ110 原厂 Android 只读复核中，电池日志报告 Qmax 合计 7213 mAh，`energy_full` 报告较低电芯的 Qmax 约 3603 mAh，原厂 SOH 为 94%。这些读数与 3191 mAh 的电量计学习满充容量各有独立来源。OnePlus 的 `sn28z729_get_qmax_parameters()` 通过 `IT_STATUS3` 读取两路化学容量。已从安装在设备上的 `oplus_chg_v2` 模块核实选择器 `0x0075`、10 字节有效载荷、两个小端容量字段及 10–12000 mAh 的边界。

模式 5 沿用 GENI 的硬件 I²C 控制器和 60 秒详情采样。两路读数完整时按电芯顺序发布到 `BatteryData.Qmax`，首次不可用时省略。刷新失败保留本次启动中最近的完整样本。`powerd` 的 23G90 路径会读取该数组。此次补齐的是电池健康计算输入，性能管理状态仍需独立接入。[23G90 健康页调用链](../analysis/battery-21.md#电池健康)

原厂真机可见 `bcl_pmic5` 和 `pmic_pon_log`。PMIH010X 与 PM8550 各有三个 BCL 级别，现场六路均为 0，绑定的冷却设备为 `kgsl`，其中较低级别还绑定 `modem_bcl`。这个现场值反映 BCL 触发情况。iOS `AgingController` 则使用 `WeightedRa`、意外断电计数和平台标定，尚未找到可以建立等价语义的输入。当前健康页继续按已有实测记录为转圈，原厂保护控制与 iOS 健康状态发布未改动。

## 验证

- Clang 与 GCC 均通过电池状态、SN28 读取、PMIC、电源发布和 GENI 回归。GENI 用例检查两路 Qmax 的顺序、越界时保留完整样本和控制器退出后的资源恢复。宿主 IOKit 回归验证数组类型、不可用字段省略和旧电量计 ABI 兼容。
- 23G90 Direct Metal 内核编译并链接 101 个单元。沿用已验证的 PLQ110 Wi-Fi 对象。未重新打包或启动 Darwin，Qmax 在 HakiOS 上的读数和使用情况待集中验收。
