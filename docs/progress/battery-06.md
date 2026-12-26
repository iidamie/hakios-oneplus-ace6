# battery-06 · PLQ110 电量计硬件 I²C

## 原厂 Android 取证

PLQ110 Android 17 在运行中把 `5-0055` 绑定到 `sn28z729-battery`。该设备的父路径经过 `9c0000.qcom,qupv3_i2c_geni_se` 和 `984000.i2c`。控制器绑定 `i2c_geni`，适配器名为 `Geni-I2C`。GIC INTID 497 的 I²C 中断计数在 Android 正常运行时增长。

| 项目 | 真机与源码核对结果 |
| --- | --- |
| 控制器 | QUP I²C Hub S1，MMIO `0x984000`、长度 `0x4000`，设备地址 `0x55` |
| 引脚 | GPIO66 SDA、GPIO67 SCL，专用复用功能 1，2 mA，上拉 |
| 时序 | GCC 19.2 MHz XO。原厂模块选择 Hub 时序表，100 kHz 条目为分频 7、SCL 高 10、低 11、周期 26 |
| 传输 | 专用 16 字 FIFO，按 8 位数据打包。组合读在两条命令之间保持总线 |
| 资源 | GCC S1、Core 和 AHB 门控。RPMh `QUP0`、`CN0`、`CN1` 对应设备树中的 `qup-core` 和 `qup-config` 路径 |

实时 FDT 与 `i2c-msm-geni.ko` 从连接的设备只读取回。设备和宿主 SHA-256 一致。用模块的运行时资源和时序表与 OnePlusOSS 源码交叉核对。[I²C 驱动](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/i2c/busses/i2c-msm-geni.c) · [GCC](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/clk/qcom/gcc-sun.c) · [互连](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/interconnect/qcom/sun.c)

## 候选实现

`ace6_battmgr=3` 启用 GENI FIFO 后端。该模式沿用现有双电芯协议和采样校验，新增对 Hub 专用时序、互连、时钟和引脚生命周期的管理。在触碰控制器前先取得互连及 GCC 时钟，检查控制器协议和忙状态，完成后恢复配置并撤回本次取得的资源。如果控制器无法结束命令，退出路径要求复位。`ace6_battmgr=2` 保留为显式 GPIO 对照。

## 验证结果

Clang 和 GCC 的 ASan/UBSan 宿主回归覆盖硬件时序、组合读写、双电芯样本校验、时钟获取失败、不可用控制器、互连应答和挂起命令的资源处理。23G90 内核完成 100 个单元的编译和链接。RAM 载荷沿用 System03、Boot、Stage1、辅助卷及 Wi-Fi 工件，回读确认保留手动五指返回。

PLQ110 / 23G90 实测 GENI 协议版本为 `0x304`。硬件后端已连续完成 48 组采样，77 份校验通过的控制台快照中无采样失败或资源恢复错误。第 48 组为 4067 / 4071 mV、整包 8139 mV、SOC 71%，USB 在线。USB 数据通道双向各校验 65,536 字节，Wi-Fi 完成关联。

五指触发后，电量计工作线程退出并报告 `live=0 safe=1`。Android 完成启动，`sn28z729-battery` 重新绑定到 `5-0055`，Geni-I2C 正常出数。Android 重启后系统显示 74%，与退出前的 iOS 电量计原始 SOC 71% 相差 3 个百分点，未做同时刻且同一口径的对照。开发打包入口 `--battery-telemetry` 选用本次已验证的硬件参数，`--battery-gpio` 可用于对照。
