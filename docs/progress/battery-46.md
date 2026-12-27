# battery-46 · ADC5 槽位恢复与 SDP 输入解除挂起

## ADC5 即时槽位

`battery-45` 中，SDAM0 曾正常出样并产生中断。首个超时发生后，mailbox 已空闲，slot 0 没有 EOC 或转换错误位。现有驱动把请求留在 `pending`，且只有等到迟到 EOC 或错误才能退出该状态，导致拔插后仍无法启动下一次采样。

原厂关闭路径以 `TIMER_SEL=0`、`PERPH_CH=0x80 | slot`、`CONV_REQ=1` 禁用指定槽位。本轮将该事务用于 HakiOS 独占的 SDAM0 slot 0。等 mailbox 确认消费禁用命令，核对槽位和定时器配置，再清除 slot 0 的迟到状态位。随后重新发起指定通道的即时转换，取得新的完成位及样本才更新温感。禁用事务或状态确认失败时维持 `pending`，温控仍判样本无效。原厂源码给出禁用事务，首个丢失完成事件的原因和运行中禁用后的恢复效果还需实机证据。[OnePlus ADC5 源码](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c)

## SDP 启动

原厂 HAL 通过 USB SET `0x33`、属性 `5`、值 `0xffffffff` 解除输入挂起，再用同一属性提交有限 ICL。本轮补齐独立的解除事务，进入前保持输出禁用并验证 SDP 受电资格。收到应答后先写回有限 ICL，再提交 FV 和 FCC、使能输出，最后恢复 FCC 与 ICL 投票。认证、连接器温度、放电引脚及最新量计限制在推进时重新核对。输入解除开始后如果发生中止，优先恢复输出禁用和输入挂起。SET 拒绝或超时也进入这条路径。仅凭原厂调用顺序还不能确认输入挂起就是 CHGR 未进入恒流的唯一原因。[原厂输入和输出事务](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L7785-L7859) · [原厂启动对照](../analysis/battery-29.md)

## 验证

Clang 和 GCC ASan／UBSan 宿主回归通过。覆盖禁用后迟到 EOC、失败重试、相邻槽位保留、双通道新样本、温控锁存、SDP 启动顺序和八个步骤的应答失败。23G90 内核编译并链接 104／104 个单元。

### PLQ110 / 23G90 真机结果

- 同一 SDP 口启动前在原厂 Android 报告 `Charging`，USB 输入限流为 500 mA。RAM 启动仅替换内核，复用 System03、Boot、Stage1、辅助卷和 Wi-Fi。Windows／WSL 读回通过，展开参数为 1021／1023 字节，定时返回关闭。USB 双向各 65,536 字节通过摘要校验，Wi-Fi 已关联。
- 两路温感读到 24 °C，重连后重新获得两路有效读数。退出时记录 7005 次 SDAM0 中断，父 IRQ 未被屏蔽。本轮已捕获片段中没有 ADC5 超时后执行槽位禁用和成功恢复的完整序列。宿主覆盖了恢复逻辑，首次完成事件缺失及真机超时恢复仍待验证。
- IOKit／IOPS 在约 120.6 s 切换至电池，126.3 s 恢复外部供电。重连后的 SDP 启动计划收到完整应答。目标为 500 mA ICL、600 mA FCC、每电芯 4510 mV FV。读回为 ICL 500 mA、输出使能 `1`、FCC 属性 6500 mA、FV 原始值 4510。CHGR `0x2606=0x87`、`0x260c=0`、`0x260e=0`、`0x2642=0x05`，IOKit 仍为 `Not charging`。量计在重连时测到 −807 mA，随后捕获的低负载采样为 0 或 −5 mA。普通 SDP 未通过充电验收。
- 首次连接的后段，温感已恢复有效，但输出属性为 `0` 后策略报 `0x880`。其中 `0x800` 来自 HakiOS 根据 `BATT_CHG_EN=0` 推导的用户暂停，`0x80` 来自相应的禁充投票。原厂的 `USER_VOTER` 是上层独立的投票来源。固件输出读回只能说明输出状态，无法单独确定是谁关闭了输出。拔插后本地旧状态失效，下一次启动计划完成，CHGR 仍未进入恒流。两者分别属于暂停来源识别和硬件充电状态转换问题。[原厂用户投票](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_wired.c#L2522-L2548)
- 归档了 124 份经 CRC 校验的控制台快照。返回后 Android 完成启动，重新绑定 SN28Z729，同一 SDP 口再次报告 `Charging`、500 mA ICL。USB 退出前捕获量计安全停止。未捕获手势触发和 Data 刷盘确认行，Android pstore 中无可用退出记录。
