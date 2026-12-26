# battery-12 · PLQ110 原厂充电状态只读协议

在现有 SN28 GENI 模式上增加显式诊断配置 `ace6_battmgr=4`。继续用 `USB_IN_STATUS` 立即发布外部供电，并在同轮的两次输入确认之间通过 PMIC GLINK 读取 `BATT_STATUS`、`BATT_CHG_EN` 和 `BATT_CAPACITY`。PMIC SOC 用于与 SN28 的实测电量对照，识别此前出现在固件回复中的固定值。三个字段均使用原厂 24 字节 GET，owner 为 32778，opcode 为 `0x30`，属性分别为 `0x00`、`0x18` 和 `0x04`。[原厂协议](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.h) · [实机原厂路径分析](../analysis/battery-11.md)

- `BATT_STATUS` 按原厂 Linux 电源接口的枚举解码，依次是未知、充电、放电、未充电和充满。原厂输出挂起查询对 `BATT_CHG_EN` 使用布尔转换，诊断采样遵循相同规则。
- 收到插拔通知后，先取走正在等待的回复，再开始新的采样。两次输入确认不一致时丢弃本轮充电状态。超时后按已有 GLINK 关闭与重连流程处理，暂时跳过超时字段，继续观察其余字段。确认输入状态切换后恢复查询。拒绝或缺失的读数记为未知。
- 诊断数据仅进入内核日志。日常 SN28 GENI 模式仍使用已验收的供电切换路径。`Ace6ChargingStateKnown` 保持 false。原厂 Android 通过独立充电策略生成系统状态，需进一步确认 HakiOS 中的固件回复实际跟随充电、暂停和充满，再用于系统属性发布。

Clang 与 GCC 的 ASan/UBSan 宿主回归覆盖 PMIC 编解码、GLINK、GENI、SN28、Darwin 电源属性及生产轮询状态机。模拟输入覆盖充电、暂停、充满、放电、无效回复、GET 超时、在途插拔及断链。23G90 内核完成 100 个编译单元和链接。本轮按要求暂停真机测试。
