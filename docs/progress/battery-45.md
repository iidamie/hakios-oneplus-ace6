# battery-45 · ADC5 完成通知与 SDP 恢复投票

PLQ110 原厂设备树将 SDAM0 的 ADC5 IRQ 接到 SPMI bus 0 APID 593 的 bit 1。原厂转换线程由中断唤醒，并保留轮询完成位的路径。HakiOS 接入 SDAM0 至 PDC、GIC 的完成通知，按原厂顺序确认 arbiter 和外设两级中断。唤醒后仍检查 slot 0 的完成位及错误，并保留超时后的晚到结果隔离。温感样本失效时继续阻止充电。[OnePlus ADC5](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c) · [OnePlus PDC](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/irqchip/qcom-pdc.c)

原厂在解除输出暂停后重投 FCC 和 ICL。SDP 启动事务现在也在得到输出使能应答后重投已限幅的电流，执行前重新检查 USB 事件、量计认证、连接器温度和放电引脚。OEM dump 的 `0x2606`、`0x260c`、`0x260e` 和 `0x2642` 独立于 PMIC FCC GET 保留原始值，用于核对固件回读、硬件状态和实际量计电流。[OnePlus 输出暂停与恢复投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L2882-L2940)

Clang 和 GCC ASan／UBSan 宿主回归通过，覆盖提前唤醒、迟到 EOC、OEM dump 截断和恢复投票期间的热保护。23G90 内核编译链接 104／104 个单元。

## PLQ110 / 23G90 真机结果

- 两路温感均读到 24 °C，温感保护资格一度通过。SDAM0 共收到 17 次中断，父 IRQ 未被屏蔽。后续左路超时时，外设 IRQ 仍开启，配置回读正确，`HS=0x01`，`CONV_REQ`、EOC 和错误位均为零，也没有待处理 IRQ。此次接入证实了中断路由有效。后续请求为何没有产生完成事件仍待定位，且拔插没有恢复量测。
- 启动事务获得全部 SET 应答，目标为 500 mA ICL、600 mA FCC、4510 mV 每电芯 FV。固件读回 ICL 500 mA 和 FV 原始值 4510，报告输出短暂使能，FCC GET 仍为 6.5 A。已捕获的 CHGR 数据保持 `0x2606=0x87`、`0x260c=0`、`0x260e=0`、`0x2642=0x05`。重连后量计仍测得 −1476 mA，IOKit／IOPS 保持未充电。普通 SDP 充电未通过。
- USB 双向各 65,536 字节通过摘要校验。拔插后，IOKit／IOPS 在约 56.2 s 切换至电池、58.0 s 恢复外部供电。日志捕获 1500 ms 五指手势、安全停止量计和 Data 成功刷盘退出。设备回到 Android 后，原厂量计重新绑定，同一 SDP 口报告 `Charging`，USB 输入约 494 mA。
- 仅替换 XNUP 中的内核，复用 System03、Boot、Stage1、Wi-Fi 和辅助 APFS。Windows／WSL 载荷读回通过，展开参数为 1021／1023 字节，关闭定时返回。

本次返回 Android 又捕获了原厂初始化时间线。`0x2642=0x05` 与输出属性 `1` 已在恒流前出现。约 5.72 s 再次解除输入和输出暂停，同时提交 FCC 投票，硬件随后从 `0x87` 转为 `0x83`。识别为 SDP 后，有效 FCC 变为 600 mA，`0x260c` 和 `0x260e` 读到 `0x0c`。原厂 IIO 两路温感连续完成 100 组读数，组间等待 50 ms。后续需把 ADC slot 0 的事务终止与安全恢复、以及原厂输入解除挂起链分别核对。当前证据不足以将 FCC GET 或充电输出使能属性当成硬件限流或充电阶段。
