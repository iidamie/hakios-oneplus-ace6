# battery-43 · PLQ110 放电 GPIO 初始化与 ADC5 完成条件

- PLQ110 原厂 `oplus_chg_v2.ko` 的 `oplus_virtual_buck_probe` 读取 `oplus,dischg-gpio`，申请 GPIO，查找 `dischg_enable` 和 `dischg_disable`，随后选择 `dischg_disable`。上一轮 HakiOS 的 GPIO6 仅完成映射和读取，留下了输入模式。原厂策略模式现在对未激活的 GPIO6 应用低电平配置，并核对每次写入、最终配置和实际电平。只读资格模式继续只探测状态，已激活的放电线保持在保护状态。
- OnePlus ADC5 中断处理同时检查 `STATUS1.EOC` 和 slot 0 的 `EOC_STS`。原厂轮询分支只检查当前槽的完成位。HakiOS 的轮询曾同时要求两个完成位。现在使用清理旧完成后重新出现的 slot 0 完成位，并继续处理转换故障、确认清除和拒绝过期样本。失败日志包含握手、请求和转换状态，用于区分固件未接受请求与转换未结束。[OnePlus ADC5 驱动](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c#L528-L679)

Clang 和 GCC 的 ASan／UBSan 回归通过。覆盖原厂策略与只读资格模式、GPIO6 初始输入态和已激活态、只有 slot 0 完成位的转换、迟到转换、两路采样和 SDP 保护。完整 23G90 内核构建链接 104／104 个单元。

## PLQ110 / 23G90 验证

- 复用 battery-42 的系统和启动资源，只替换 XNUP 内核。展开参数为 1021／1023 字节，保留手动返回。USB 双向各 65,536 字节通过校验，Wi-Fi 完成关联。
- SDP 阻塞掩码由 `0x290` 降为 `0x90`。放电 GPIO 已通过资格检查，剩余条件为连接器温度和由其触发的禁充投票。左路 ADC 超时后读到 `HS=0x01`、`STATUS1=0`、`EOC_STS=0`、`ERRORS=0`、`CONV_REQ=0`。当前采样未得到有效的 slot 0 完成标记。
- USB 恢复后 iOS 继续报告未充电。候选 ICL／FCC／每电芯 FV 仍为 500 mA／600 mA／4510 mV，PMIC 保持输出关闭，实读 ICL 1.5 A、FCC 6.5 A、FV 原始值 8,900,000。量计至少完成 36 次采样，样本 36 为 −243 mA。普通 SDP 充电未通过。
- 系统观测到一次 USB 断开及恢复，运行时间戳分别为 68,539 ms 和 73,103 ms。断开时为电池供电，重连时恢复外部电源且保持未充电。
- 归档 117 份通过 CRC 校验的控制台快照。退出时量计安全停止，Data 恢复通过。Android 开机后重新绑定原厂量计并报告 `Charging`。

原厂虚拟 Buck 还在探测时为两路 NTC 应用 `usbtemp_l_gpio_default` 和 `usbtemp_r_gpio_default`。运行设备树将它们分别映射到 PMIH010X SID7 的 GPIO6 和 GPIO18。Android 读回 PPID `0x78d`／`0x799`、subtype `0x13`／`0x12`，两者的 `MODE_CTL=0`、`DIG_PULL_CTL=5`、`OUT_SOURCE_CTL=0`、`EN_CTL=0`。继续对照 SDAM0 的写入回读、请求和中断状态；目前证据不足以将缺失的完成位归因于引脚状态。

同次 Android 对照用 SPMI tracepoint 捕获到 7 字节转换配置、单字节启动请求与 `adc-sdam0` 完成中断。两次主动读取从启动写入结束到进入中断分别约 0.60 ms 和 0.73 ms，读到的温度通道电压为 812,737 和 812,024 µV。原厂轨迹可用于区分 HakiOS 写入与转换生命周期的差异。
