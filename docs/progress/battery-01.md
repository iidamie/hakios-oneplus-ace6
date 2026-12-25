# battery-01 · PLQ110 电池与 USB 供电状态

K90 已验证电量及 USB 插拔的即时显示，其供电属性发布和通道生命周期可供参考。K90 的电量计是 BQ27Z561，充电接口使用 Xiaomi MCA。NX789J 的 ADSP 电池管理实现包含 Qualcomm 标准 GET。Ace 6 的 PLQ110 设备树及 Android 驱动绑定确认 `oplus,hal_sm8350` 位于 LPASS 的 `PMIC_RTR_ADSP_APPS` 通道，查询字段按 OnePlusOSS 的 `oplus_hal_adsp.h` 核对。[K90 内核](https://github.com/iola1999/hackios-xnu-kernel/tree/f7cbf2d) · [NX789J 源码](https://github.com/GIT-LINCC/nx789j-hakios-ios26/tree/983e376) · [OnePlusOSS](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750)

## 已接入

- 在现有 ADSP GLINK 边上添加独立的 PMIC 通道、收发 intent 和回复状态，使用既有 ADSP 工作线程。匹配正式 GET 响应的长度、owner、opcode 和属性 ID。超时后等待旧通道双向关闭再发新请求，因为该协议没有事务 ID。
- 一轮内读取电量、在位、温度、电压、电流、充电状态及 USB 供电，插线时读取可用的 USB 补充字段。前后两次 USB 在线状态一致时才发布整组读数，沿用 Darwin 的 `IOPMPowerSource`。本轮范围限于只读遥测。
- 使用 `--battery-telemetry` 显式选择待验功能，载荷带 `ace6_battmgr=1`。当前候选复用 System03 及正式辅助卷，保留五指返回。

## 验证

Clang 与 GCC 的 ASan/UBSan 回归通过，覆盖标准 GET、签名电流转换、畸形回复、GLINK intent、分片、背压、迟到回复及关闭重连。原有 ADSP SMEM 和电源属性宿主回归通过。完整内核 97 个编译单元通过并链接，XNUP 和辅助卷完成回读。

### PLQ110 · iOS 26.2 23G90 真机

- 使用 `6a3431f2` 内核完成一次 RAM 启动。运行态 USB 双向各传输 65,536 字节，校验通过。
- LPASS 的 PMIC 通道实际返回 USB 遥测。初始枚举后，连续日志另记录到 `external=1 → 0 → 1`，断开时 USB 属性清空，重新枚举后恢复 `SDP`、约 4.90 V 和 0.50 A。
- 电池 GET 在上述变化期间持续返回 50%、4.00 V、0 mA、25.00 °C、状态 `2`。此前同机 Android 读得约 47%、3.86 V、−205 mA、21.7 °C，并报告 `Charging`。本轮确认 USB 供电遥测可读，电池遥测和实际充电状态未通过验收。
- 采集期间校验了 56 份控制台快照。设备已返回 Android，并确认 `sys.boot_completed=1`。

### 后续

- PLQ110 Android 的电池属性由 Oplus 电量计体系发布。`SN28Z729` 位于 GPIO66/67 对应的 `0x984000` I²C 控制器，地址 `0x55`。Ace 6 的 V52/V53 已验证其只读字事务、原始测量和百分比发布。后续从独立电量计恢复电池读数，保留原始整包电压与单电芯电压的区别。[V52/V53 电量计记录](../../hackios-xnu-kernel/devices/ace6/power/README.md)
- 原厂 HAL 源码还有 ADSP 电量计初始化入口。其对本机 GET 读数的影响仍待确认。充电状态继续追踪 PLQ110 的原厂来源，USB 在线、电压和输入电流仅作为外部供电属性使用。
