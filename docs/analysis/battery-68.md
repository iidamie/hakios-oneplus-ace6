# PLQ110 UFCS 电压与电流事务

## 原厂传输

PLQ110 安装模块的 `oplus_chg_adsp_ufcs_pdo_set()` 在发送前等待 `BC_UFCS_POWER_READY`（通知 `0x70`），最多检查 37 次，每次间隔 20 ms，退出或拔线时停止。非 SOCCP 路径使用 owner 32778、请求类型 1 和 USB SET opcode `0x33`，依次发送 24 字节电压（属性 `0x37`，mV）与电流（属性 `0x38`，mA）请求。原厂在两条 SET 成功后清除就绪位。源端测量来自独立读回。[原厂 ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c) · [同机取证](battery-67.md)

## Ace 6 事务与失败边界

- 宿主候选复用实际 PMIC 的单应答槽。每个阶段重新核对当前附件、GLINK 通道代次、认证判决和保护限流。电压收到匹配的成功应答后才允许发送电流；收到电流成功应答后才确认整对请求。就绪在完成时清除，与原厂一致。下一对请求须等待新的就绪事件。
- 原厂会尝试两条写入再汇总错误。Ace 6 在电压失败或保护撤销时停止推进，部分写入和应答超时都要求走退出流程。超时先退休应答槽，避免晚到应答完成下一笔写入。已换通道时，旧事务不读取新槽，也不继承原会话的退出权限。硬件关断与交接仍需要独立读回。
- 模式 11 的探测读回和退出应答在 GLINK 锁内核对代次。附件已变但通道仍在时，消费旧应答并作废结果；通道已换时保留新通道的槽。探测继续使用 5 V 路径。

高功率运行时仍需原厂认证提供方、外壳温度和完整充电曲线、SC8517 持续保护及统一关断验收。[认证来源](battery-64.md#认证提供方与固件判决) · [物理看门狗取证](battery-67.md#物理看门狗)
