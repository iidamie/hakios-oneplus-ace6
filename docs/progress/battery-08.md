# battery-08 · PLQ110 原厂容量口径与 Darwin 电源状态

## 容量口径

PLQ110 原厂 Android 的第二次总线对照仍从 SN28Z729 的 `0x12` 收到 `77 0c`，即 3191 mAh。原厂 HAL 直接使用这个字作为学习满充容量。`0x10` 返回 2188 mAh，Android `charge_counter` 公布 4376 mAh，对应原厂 MMS 在串联设备上乘电芯数的等效容量。系统 `VOLTAGE_NOW` 取最高电芯电压，`CHARGE_FULL` 与 `CHARGE_FULL_DESIGN` 均使用 7800 mAh 的板级设计值，自定义 `battery_fcc` 为修正后的 6946 mAh。[原厂 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/gauge_ic/oplus_hal_sn28z729.c) · [MMS 聚合](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/mms/oplus_mms_gauge.c) · [Android 电源属性](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_gki.c)

Darwin 继续使用约 8 V 的整包实测电压，配套发布串联电荷量。先前 3191 mAh 的读数来自整个串联组的电量计，单独两节的满充容量需要分别测量。电量百分比使用 SN28Z729 的 SOC。[容量寄存器与真机验收](battery-07.md)

## 原生电源接口验收

PLQ110 / 23G90 复用 battery-07 内核、System03、Boot、Stage1、Wi-Fi 和启动参数。临时 RAM 辅助卷运行仓库已有的 `battery_test`，通过 IORegistry 与 IOPS 读取，再经控制台采集。APFS 与 XNUP 回读确认只新增测试程序和相应的 launchd 作业。

IORegistry 中的 `HakiosBattery` 报告 `AppleRawMaxCapacity=3191`、`DesignCapacity=3900`、`CycleCount=374`，同一次读取的 `AppleRawCurrentCapacity=2184`、整包 `Voltage=7880` mV、两电芯为 3939 / 3941 mV。powerd 的 `IOPSGetPercentRemaining` 返回成功，读出 69%。USB 在线时，`ExternalConnected` 是 true，IOPS 电源类型是 `AC Power`。运行态 USB 双向各 65,536 字节校验通过。

拔线和插回过程中，PMIC 报告 `1 → 0 → 1`，SN28 连续出样，IORegistry 的 `ExternalConnected` 和 IOPS 的电源类型随之切换。用户观察到两个方向均有明显延迟。插回后，日志记录到 PMIC 已恢复在线而 powerd 的下一笔观测仍显示 `Battery Power`。随后设备回到 Android，原厂电量计再次绑定。

`Ace6ChargingStateKnown` 为 false。原厂重复采样中，USB 在线且状态为 `Charging` 时电池电流出现了不同方向的读数，USB 在线状态和电流方向均只能描述各自的观测量。原厂 `BATT_GET_CHG_PATH_STATUS` 读取的是充电通路状态，`BATT_CHG_EN` 对应输出挂起查询。实际充电状态继续等待独立来源的交叉验证。
