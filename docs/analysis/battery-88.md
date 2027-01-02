# battery-88 · PLQ110 USB 输入挂起读回

`battery-87` 在原装充电器上收到 USB ICL SET 0 的成功应答，随后 USB ICL GET 返回非零，首次 PDO 因 `EBUSY` 中止。该轮缺少实际挂起值。[真机结果](../progress/battery-87.md)

## 同机原厂路径

| 接口 | PLQ110 ADSP 实现 |
| --- | --- |
| USB GET `0x32/5` | 双电芯 `scpqchg2s_extfg_r1` 的属性处理器在 `0x600979b8` 调用 `0x6010d9c0`，技术层回调读取 `0x2952` 并以每步 50 mA 换算限流读回。回复以 µA 表示。 |
| USB SET `0x33/5`，值 `0` | `0x6004a180` 经 `0x6003ef90` 进入 `0x60040640`。同机双电芯控制诊断中的输入挂起来自 `0x2954` bit 0。挂起操作可保留原来的限流寄存器值。 |
| USB GET `0x32/0x1d` | 原厂 HAL 定义为 `USB_SUSPEND_PMIC`。双电芯属性处理器在 `0x60097c30` 调用 `0x6010d580`，从技术层回调 `0x6012aea0` 取 `0x2954` bit 0。 |

因此，限流寄存器为非零无法用来判定 buck 输入仍开启。原厂诊断 `oplus_chg_ctl_info_check` 也分别读取 `icl_final`、`icl_set` 和 `usb_suspend`。固件 `0x1d` 的封装层未显式转发底层寄存器读取错误。真机验收需要核对该属性在本机上的结果，当前仅用于 5 V／800 mA 显式开发配置，SC8517 持续关断。[OnePlus HAL 属性定义](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.h) · [原厂固件比对方式](battery-47.md#adsp-读写链)

## 驱动修改

模式 13 保留原厂 SET ICL 0，随后在同一附件和 GLINK 通道内读取 `USB_SUSPEND_PMIC`。只有明确读到 `1` 才启动首次 PDO。读回缺失、拒绝或读到 `0` 进入既有退出流程。如果输入或角色状态在读取期间失效，重新确认输入后重读挂起状态。DCP AICL 仍使用原来的 ICL 属性读取当前限流设定。

## 验证范围

Clang 和 GCC ASan／UBSan 回归通过。夹具覆盖 `0x32/0x1d` 报文、非布尔值和其他属性应答、挂起未生效、读取失败、输入变化后的重新读取以及通过后的两条 PDO SET。23G90 内核完整构建 105／105。
