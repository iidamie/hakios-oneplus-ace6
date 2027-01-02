# battery-44 · PLQ110 连接器温感引脚与 ADC5 事务

原厂 Android 的 SPMI 映射将 USB-C 左右温感引脚定位到 PMIH010X GPIO6、GPIO18，对应 PPID `0x78d`／`0x799`、APID 645／647。按原厂虚拟 Buck 选择的引脚状态配置正常功能、无上下拉和高阻。初始化核对外设标识与配置回读。需要写入时先关闭数字引脚驱动，再配置引脚，避免改变复用功能时驱动热敏电阻线路。引脚无法通过资格检查时，SDP 温度保护保持生效。

ADB 取证中，原厂 ADC5 在提交 7 字节配置后单独启动转换，完成后读取 slot 0 的结果。HakiOS 现在在启动前回读两段 SPMI 数据并比较配置。宿主用例覆盖第二段数据未写入时拒绝启动，以及两路引脚 APID、原厂引脚配置和既有充电保护。失败时记录配置、转换状态和 SDAM0 中断状态，便于区分传输失配与转换未完成。[OnePlus ADC5 驱动](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c#L433-L610)

Clang 和 GCC ASan／UBSan 回归通过，23G90 内核链接 104／104 个单元。载荷复用 battery-43 的启动资源和 System03，展开参数为 1021／1023 字节。

## PLQ110 / 23G90 真机结果

- 左右引脚通过回读，ADC5 曾得到有效样本，分别为 1,011,526 µV 和 1,010,229 µV，两路均换算为 24 °C。连接器资格通过时，SDP 阻塞掩码从 `0x90` 变为 `0`。
- 随后左路配置回读正确，启动后请求位和槽请求位清零，未观察到 slot 0 完成或错误。超时快照为 `HS=0x01 STATUS1=0 EOC_STS=0 ERRORS=0 CONV_REQ=0`，IRQ 配置为上升沿，外设中断未使能。当前证据确认写入了转换配置，尚不能判断为什么后续请求没有发布完成。没有证据证明中断使能是转换成功的必要条件。
- 在温感资格有效期间，PMIC 读到输出使能、ICL 500 mA 和 FV 原始值 4510。FCC 属性仍返回 6.5 A，与 600 mA 策略值不符，不能据此确认硬件有效 FCC。温感失效后输出关闭，量计样本 24 为 −884 mA，iOS 维持未充电。普通 SDP 充电未通过。
- USB 双向各 65,536 字节通过校验。iOS 在约 54.5 s 切换到电池供电，约 58.3 s 恢复外部电源，重连后状态仍为未充电。
- 归档 67 份 CRC 校验的控制台快照。设备已返回 Android，原厂量计重新绑定，同一 USB 口报告 `Charging`。控制台未保留本次手势和 Data 退出的末尾日志。

## 返回 Android 后的策略对照

同一 SDP 口的 Android 有效投票为 500 mA ICL、600 mA FCC 和 4490 mV 每电芯 FV。ADSP 寄存器快照的 `0x2606=0x83` 显示恒流阶段。Android 充电日志记录电池 26.9 °C、策略壳温 36.9 °C，同次采样的物理 `shell_back` 为 29.316 °C，CV 降额为 20 mV，`dec_delta=0`。第三方模块的 `opbatt_shell_temp_apply` 覆盖分支返回 36.9 °C，与日志温度吻合。4490 mV 是原厂投票使用覆盖后输入所得的结果（4510 − 20 mV）。HakiOS 当次的 4510 mV 使用量计温度（4530 − 20 mV）。复核原厂 FV 时使用未覆盖的温度输入。[OnePlus 充电温区与 FV 投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c#L1094-L1160) · [来源复核](battery-92.md)
