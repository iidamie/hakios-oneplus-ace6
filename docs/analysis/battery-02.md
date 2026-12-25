# battery-02 · PLQ110 原厂电量计与充电状态

从运行 Android 的 PLQ110 只读提取正在加载的 `oplus_chg_v2.ko` 和 `qti_pmic_glink.ko`。设备与宿主的 SHA‑256 一致。使用 `llvm-nm-20` 和 `llvm-objdump-20 -dr` 核对 AArch64 指令、重定位和跳转表，再与同一台设备的实时设备树、开机日志及电源属性交叉验证。下文的地址是该版模块的 `.text` 节偏移。提取件、原始日志和反汇编留在本地。

## 电量计与电芯电压

PLQ110 使用双电芯电池。真机设备树中的 `SN28Z729` 节点和充电 HAL 节点都声明 `oplus,batt_num = 2`，与设备实况一致。

- 实时设备树把 `oplus,mms_gauge` 接到 `oplus,virtual_gauge`。虚拟电量计下面同时有 GPIO66/67、I²C `0x984000`、地址 `0x55` 的 `SN28Z729`，以及 `oplus,adsp_gauge`。虚拟层会先用设备树函数表检查子设备是否提供对应操作。反汇编核对了单电芯最大电压 `0x192`、电流 `0x194`、温度 `0x195` 和电量 `0x196`。这些操作都在本机 SN28Z729 的函数组中。ADSP 子设备的函数组除了生命周期操作，只列出 `0x1c0`。模块跳转表将它解析为 `oplus_get_subboard_temp`。
- `sn28z729_get_batt_volt` 在 `0xf888c` 设置命令 `0x71`，随后要求读取四字节，并在 `0xf88a8` 和 `0xf88b8` 分别取两个小端 16 位电芯电压。原厂 Android 的 `VOLTAGE_NOW` 来自 `GAUGE_ITEM_VOL_MAX`，表示其中较高的电芯电压。早期 V52/V53 通过标准字寄存器 `0x08` 读到的约 7.7 V 属于整包电压。两种测量应按各自含义保留。[OnePlusOSS 电量计实现](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/gauge_ic/oplus_hal_sn28z729.c) · [Ace 6 V52/V53 记录](https://github.com/iidamie/hackios-xnu-kernel/blob/6a3431f2a447cbd787b4e15e48cce76dd85864be/devices/ace6/power/README.md)

## ADSP 初始化与充电状态

- `battery_chg_probe` 在 `0x1f56c8` 注册 PMIC GLINK 客户端，随后在 `0x1f5778` 至 `0x1f57a8` 组装并发送 24 字节初始化请求。对应原厂头文件的 `BATT_ADSP_GAUGE_INIT`，命令为 `0x31`，属性为 `0x26`，值为 `1`。同一次 Android 开机日志记录了初始化成功。当前 Ace 6 只发送 GET，因此缺少这一步。它是否影响 iOS 启动时的 PMIC 电池 GET 回复，仍待针对性对照。[OnePlusOSS HAL 启动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c) · [请求与响应定义](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.h)
- 原厂 `battery_psy_get_prop` 的状态分支经 `oplus_gki_get_batt_status` 读取 Oplus `common` 主题。`oplus_comm_check_battery_status` 在 `0x277d8` 与 `0x277ec` 分别检查放电和停止充电条件，结合电池在位、供电、充满、温度和充电策略决定状态，变化后发布 `COMM_ITEM_BATT_STATUS`。`oplus_gki_subscribe_comm_topic` 在 `0x2784` 实际读取对应项目 `8`。开机日志记录了该路径先后报告 `Not charging` 和 `Charging`。[OnePlusOSS 充电策略](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c) · [系统电源属性发布](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_gki.c)

## 验证范围

Android 实测样本为 49%、最高电芯 3.861 V、最低电芯 3.856 V、电池电流 −139 mA、29.4 °C，系统报告 `Charging`。同一采样的 USB 为 `SDP`、4.881 V、491 mA。两套字段有独立的数据来源。此前 `battery-01` 已通过 USB 供电遥测验收，iOS 的 PMIC 电池 GET 回复与真机测量的电量、温度及电压语义仍有差异。[battery-01 真机记录](../progress/battery-01.md)

Clang 和 GCC 下的 ASan/UBSan 复验通过，覆盖 296 项 SN28 只读事务与 GPIO 恢复、20 项电源属性契约和原有 PMIC GLINK 编解码及通道测试。本轮新增的是原厂实机驱动分析。下一版从 SN28Z729 分别读取两节电芯电压和整包电压，发布时按目标字段的单位与语义取值。电量百分比采用电量计的 SOC，容量采用原厂接口定义及实测单位，禁止按电芯数量倍乘。集中验收时在同一采样轮次核对两路电芯、整包电压、SOC、USB 供电及系统充电状态。`BATT_ADSP_GAUGE_INIT` 对固件侧读数的影响和 HakiOS 可使用的实测充电状态来源仍待验证。
