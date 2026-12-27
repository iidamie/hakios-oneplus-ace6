# PLQ110 DCP 原厂协议与保护契约

## 证据来源

本轮从 PLQ110 原厂 Android 提取 `oplus_chg_v2.ko` 和运行时设备树，使用 Rizin／RzGhidra 反编译，再用 ELF 符号、AArch64 指令与重定位核对关键参数。提取模块的摘要与当前设备模块一致。原始模块、反编译输出和设备树保存在本地。

公开源码基准为 OnePlus SM8750 模块树的 `b8d60e4c`。原厂公开源码与当前安装模块分别核对，具体接口以同机模块和设备树为依据。[OnePlus ADSP 充电 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

## 类型与预算

`oplus_chg_8350_get_charger_type()` 将原始适配器类型 2 和 9 映射到普通 DCP。非 SOCCP 路径同时读取 USB subtype，GET 为 `0x32/13`。subtype 为 1、2、4 时，原厂分别使用 VOOC、SVOOC、QC 分类。本轮普通充电资格检查保留这些覆盖规则，缺失 subtype 时重新资格检查。

PLQ110 设备树的 DCP 输入功率预算为 10000 mW，5 V 下得到 2000 mA ICL。FCC 使用 DCP 温区表，并结合最高电芯电压的 3980 mV 档位、显示亮灭状态、CV 记录与过压降额计算。认证、温感、湿度、受电角色和放电 GPIO 继续参与资格判断。

## AICL

同机 `oplus_chg_8350_set_icl()` 的 5 V 路径按 500、900、1200、1350、1500、1750、2000 mA 探测。每档 SET 后至少等待 50 ms，再读取 collapse 与输入电压。最高电芯电压超过 4100 mV 时，判定阈值由 4500 mV 提高到 4550 mV。

| 当前档位 mA | collapse 或低压后的档位 mA |
| --- | --- |
| 500 | 500 |
| 900 | 500 |
| 1200 | 900 |
| 1350 | 1200 |
| 1500 | 1200 |
| 1750 | 1200 |
| 2000 | 1500 |

1200／1350 mA 目标会继续探测到 1500 mA，成功后提交 1200 mA。首档 collapse 保留原厂 3 秒后重试和最多 3 次重试预算。

Ace 6 的执行器复用 ADSP worker 和单个 PMIC 事务槽，等待时交还 worker。输入先在 500 mA 下启动，得到输出使能读回后再探测。最终 SET 后单独读取实际 ICL，保留请求值与固件有效投票之间的区别。事务失败、USB 代次改变或保护撤销时，排空当前事务，关闭输出并挂起输入。

## Type-C 关断与恢复

同机 `qcom_typec_port_role` 表为 `0,1,2,0,4,3,4,4`。过热处理传入索引 5，实际 SET 值为 3。恢复传入索引 6，实际 SET 值为 4。

`oplus_chg_8350_get_typec_mode()` 读取当前角色并将零映射为 sink、非零映射为 source。GET 与 SET 的数值含义不同。候选执行器曾将 GET 与配置值 3／4 比较，这会阻止保护状态机前进。现按原厂 SET 应答契约处理 Type-C 配置，并独立核对输入挂起读回和 GPIO 电气读回。

正常协议的过热顺序为关闭 CC、等待至少 15 ms、挂起输入、等待至少 20 ms、拉高放电 GPIO。冷却恢复先拉低 GPIO，再发送原厂 Type-C 恢复配置。恢复失败保留 trip，恢复期间再次升温重新执行关断。CC 关闭引起的拔线通知保留冷却采样，退出路径负责排空并释放 ADC 资源。解除 trip 后重新进行完整附件资格检查，再由充电启动流程解除输入挂起。

## 验证边界

Clang 与 GCC ASan／UBSan 已覆盖协议分类、AICL 阶梯与回退、最终限值读回、事务撤销、保护动作顺序、SET／GET 失败、超时、GPIO 失败及恢复中复热。完整内核编译链接通过 104／104 单元。

DCP 实际限值、充电电流、原厂充电器换线、协议切换和物理温控恢复仍需真机验收。现有连接器 cooldown 继续按保护条件阻止充电，原厂 cooldown 有效等级与正常协议降流映射仍待完整核对。
