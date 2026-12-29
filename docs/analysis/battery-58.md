# PLQ110 QC 3.0 适配器协商

## 原厂行为

同机 Android 的 `oplus_chg_v2.ko` 与先前提取的模块 SHA-256 一致，摘要为
`bffc5c7ad2aaabab24a3f27ba15126dd163b8c73797a91758f3756e5e69aeeeb`。
核对反编译、AArch64 指令与 OnePlus SM8750 对应版本源码中的下列入口。

- `battery_chg_update_usb_type_work()` 将 `HVDCP`（0x80）、`HVDCP_3`（0x81）
  和 `HVDCP_3P5`（0x82）归入 Linux DCP 电源类别。板级 buck HAL 的
  `oplus_chg_8350_get_charger_type()` 用子类型 4 将非 PD 适配器映射到逻辑 QC2。
- 有线策略将逻辑 QC2 和 QC3 交给同一电压切换任务。该任务通过
  `oplus_wired_set_qc_config(OPLUS_CHG_QC_2_0, target)` 请求固定电压。同机
  `oplus_chg_8350_set_qc_config()` 检查版本参数为 0，否则返回 `-EINVAL`。
  非 SOCCP 分支发送 PMIC GLINK 电池 SET 属性 `0x1a`，等待 350 ms 并读回 VBUS。
- 已核对的 AP 入口支持固定电压请求。PLQ110 板级配置允许 5 V／9 V，
  尚无可验证的原厂 AP 接口用于发送 QC 3.0 连续调压脉冲。
  [OnePlus SM8750 源码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/tree/b8d60e4ca773ae7ffcfa62fe9611f2454561b556)

## 接入与验收条件

模式 10 接受 `0x81` 或 `0x82` 且子类型为 4 的适配器。固定电压线程保留原始类型，
沿用 [PLQ110 固定电压接口](battery-57.md) 的保护和时序。只有完成 500 mA 限流
读回、升压请求和实际 VBUS 核对才使用 9 V AICL。子类型缺失或冲突时禁止升压。
模式 9 的 QC 2.0 分类保持原样。

原装多协议适配器此前在 23G90 的实际报告是类型 9、子类型 0。真机需记录识别请求
是否得到 ACK、之后的类型和子类型，以及实际 VBUS。若本轮仍识别为 DCP，验收范围
为 DCP 充电及换线回归，QC 3.0 适配器的固定电压协商仍待验证。

## 原厂运行时对照

在同一台 PLQ110 的 Android 上以同一适配器与线材采样。CPA 日志记录
`UFCS protocol identify start`，随后认证通过并取得两组 PDO。原厂
`BATT_SOC_VOTER` 在 96% SOC 投票禁止充电，`oplus_ufcs_switch_check_work()`
退出 UFCS 模式。`protocol_type=6` 与内核 UFCS 日志对应，属于 configfs 对外的
快充子类型。`adapter_power=120000` 是协商能力，采样的最高 VBUS 为 5246 mV。
受同一电量策略限制，本次 Android 对照覆盖 UFCS 识别和保护退出。
[原厂 UFCS 状态机](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c)
