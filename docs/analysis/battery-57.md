# PLQ110 QC 2.0

## 原厂证据

检查同一台 PLQ110 的 Android `oplus_chg_v2.ko`。模块摘要为
`bffc5c7ad2aaabab24a3f27ba15126dd163b8c73797a91758f3756e5e69aeeeb`。
将 `oplus_chg_8350_qc_detect_enable`、`oplus_chg_8350_set_qc_config`、
`oplus_wired_qc_config_work` 和 `oplus_wired_qc_check_work` 的反编译与指令、
重定位和 OnePlus 对应源码核对。设备树配置取自 PLQ110 的运行时 FDT。

- 非 SOCCP 使用 PMIC GLINK owner 32778、请求类型 1、SET opcode `0x31`
  与电池属性 `0x1a`。值 0 启动识别，`BC_QC_DETECT`（`0x54`）报告
  固件识别事件。事件本身不能授权升压。原厂继续依据 `USB_ADAP_TYPE` 和
  `USB_ADAP_SUBTYPE` 判定协议。
- Android 由 CPA 调度识别。HakiOS 的模式 9 只在固定 5 V 的普通 DCP
  已通过保护核对、确认输出与限流后发起一次 QC 探测。普通 DCP 等待窗口
  为原厂的 20 秒，之后恢复 DCP AICL。只有 QC 2.0 分类允许继续协商。
- 原厂切换电压前投票 500 mA，SET 后等待 350 ms，再读 VBUS。
  9 V 至少达到 8 V，失败则请求 5 V。板级有线节点的 QC 预算为 18 W，
  ICL 上限为 2000 mA。升压与降压使用真实最高电芯电压和板级
  5000／5100 mV 阈值。该节点没有启用 `oplus,pdqc12v-support`。
- QC 的温度和电芯电压档位使用设备树中的 QC FCC 列，保留亮屏限制、
  实际电池认证、CV/FV 投票和原有连接器保护。协商前保持 500 mA，
  只在确认 9 V 后复用 AICL 阶梯，并用 8 V 下限判断该阶段 VBUS。
  原厂连续六次低输入电流、无净充电的回落条件也接入本轮。
- 正常退出时，如果本轮请求过 9 V 且仍有 QC 受电连接，ADSP
  关闭前按原厂思路回到 5 V，并独立检查读回值。

原厂参考提交 `b8d60e4ca773ae7ffcfa62fe9611f2454561b556`。
[OnePlus SM8750 源码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/tree/b8d60e4ca773ae7ffcfa62fe9611f2454561b556)
