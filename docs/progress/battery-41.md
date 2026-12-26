# battery-41 · GENI 等待、放电 GPIO 与 SDP 启动保护

- Ace 6 板级表缺少通用 SPMI 映射所需的资源项。PM8550VS GPIO6 改用 PLQ110 原厂运行设备树确认的 bus 0 和 EE 0，按实时 APID 与所有者映射通道。连接器 ADC 使用同一套映射逻辑。
- PM8550VS GPIO6 的外设类型应为 `0x10`，LV/MV 子类型范围为 `0x10` 至 `0x13`。修正此前误用寄存器偏移 `0x04`、`0x05` 的身份判定。资格检查继续要求 AP 写权限、原厂输出配置和实际低电平。[OnePlus PMIC GPIO 源码](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/pinctrl/qcom/pinctrl-spmi-gpio.c#L2202-L2227)
- SN28 GENI FIFO 的可睡眠事务采用原厂事务预算。短事务继续轮询，超出短轮询窗口时释放 CPU。超时记录 GENI 状态、线电平及硬件进度，RTL Hub 在确认总线线路恢复后执行取消。[OnePlus GENI 源码](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/i2c/busses/i2c-msm-geni.c)
- SDP 写入在处理当前 GLINK 应答后丢弃被 USB 事件作废的启动计划。在使能输出前重新检查新鲜量计数据、电池认证、双路连接器温度和放电 GPIO。FV 投票单独变化时重发配置，使用已确认的每电芯设定记录比较。

Clang 和 GCC 宿主回归覆盖上述事务等待、GPIO 身份、过温、USB 事件和单独改变 FV 的场景。23G90 内核完成 104 个编译单元的链接。XNUP 只替换内核条目，保留 1021／1023 字节的实际展开启动参数和五指返回。

## PLQ110 / 23G90 验收

- SN28 首样为 90%，后续至少完成 24 组采样，电池认证通过。样本 24 读到双电芯 4194／4193 mV、整包 8386 mV、电池电流 −1010 mA。已采集片段中未再观察到 GENI 超时。
- 拔插后，IOKit 与 IOPS 从外部电源切换到电池，再切回外部电源。USB 数据传输双向各通过 65,536 字节校验，Wi-Fi 完成关联。
- 重连后策略算出的候选 ICL 为 500 mA、FCC 为 600 mA、降额后每电芯 FV 为 4510 mV。PMIC 读回 ICL 为 1.5 A、FCC 为 6.5 A、FV 原始值为 8,900,000，输出关闭。`0x290` 对应连接器温度、放电 GPIO 和由两者触发的禁充投票。iOS 始终报告未充电，普通 SDP 充电未通过。
- 归档 27 份 CRC 通过的控制台快照。退出日志显示量计已停止且资源安全、Data 成功恢复。Android 已完成开机，原厂量计重新绑定并显示 `Charging`。

后续需要区分 ADC5 SDAM0 绑定与转换结果，以及 GPIO6 的 APID、所有权和当前寄存器配置。当前快照确认两个保护条件未通过，尚未保留足以区分它们具体故障阶段的启动读回。
