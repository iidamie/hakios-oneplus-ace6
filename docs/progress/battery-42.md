# battery-42 · PLQ110 SPMI APID 与 SDP 保护通道

上一轮 SDP 策略因连接器温度和 USB 放电 GPIO 缺少有效输入，保持充电器输出关闭。核对 PLQ110 原厂 Android 的寄存器、映射表和设备树后，修正两个保护通道的访问条件。

- PMIC 仲裁器 v7 的 PLQ110 bus 0 在 core offset `0x2000` 处有 1024 项 APID 表。原 512 项上限在查表前拒绝了该总线。原厂映射中 ADC5 SDAM0 `0x090` 为 APID 593，PM8550VS GPIO6 `0x98d` 为 APID 665。电源驱动按实际映射长度限制查找范围，并继续检查 AP 写入所有权。[OnePlus SPMI 源码](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/spmi/spmi-pmic-arb.c)
- SID9 pinctrl 基址 `0x8800` 对应 GPIO1。GPIO6 的寄存器块在 `0x8d00`，真机读回为 subtype `0x13`、VIN0、无上下拉、低驱动强度 `1`、输入输出模式 `2`、使能且实际低电平。更新 GPIO6 地址、设置和读回契约。[OnePlus PMIC GPIO 源码](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/pinctrl/qcom/pinctrl-spmi-gpio.c)

Clang 与 GCC ASan／UBSan 宿主回归通过，覆盖高位 APID、越界拒绝、写入所有权、GPIO 状态、两路 ADC、过温保护、SN28、PMIC／GLINK、SDP 启动与 IOKit 发布。23G90 内核编译并链接 104／104 个单元。

## PLQ110 / 23G90 验证

- 复用 System03、Boot、Stage1、Wi-Fi 和辅助卷，XNUP 只替换内核。真机读到 1021／1023 字节的展开参数，定时返回关闭。运行时 USB 双向各验证 65,536 字节，Wi-Fi 完成关联。
- GPIO6 在 APID 665 获得 AP 写权限，身份和实际低电平读回通过。启动时其模式为输入、pull `0x04`，还未应用原厂 `dischg_disable` 配置。ADC5 SDAM0 映射到 APID 593，左路转换请求在等待完成时超时。
- 系统显示电量并发布过外部电源离线及恢复事件。SDP 候选 ICL／FCC／每电芯 FV 为 500 mA／600 mA／4510 mV。保护掩码 `0x290` 仍存在，PMIC 实际读回 ICL 1.5 A、FCC 6.5 A、FV 原始值 8,900,000，输出关闭。iOS 仍报告未充电，量计样本 24 为 −282 mA。正常 SDP 充电未通过。
- 归档 97 份 CRC 校验通过的运行时控制台快照。设备已回到 Android、开机完成并重新绑定原厂 SN28 量计。最后一份运行时快照未保留触发返回的手势标记。

下一轮补齐原厂 GPIO 探测时的低电平配置，对照 ADC5 原厂轮询的 slot 0 完成条件，并区分请求未清、握手忙、转换故障和完成位缺失。
