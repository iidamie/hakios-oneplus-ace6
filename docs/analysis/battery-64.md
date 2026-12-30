# PLQ110 UFCS 认证判决与充电监控边界

## 认证提供方与固件判决

已按 SHA-256 核对 PLQ110 当前安装的 `/odm/bin/hw/ufcsd`。守护进程经 `/dev/ufcs_dev` 收到材料请求，再进入 ELF 内部提供例程。导入表、实际外部调用及 init 配置均未发现独立认证 RPC。程序由 `/system/bin/linker64` 加载，依赖 Bionic、Android 日志和基础库及 libc++。23G90 尚无可运行的原厂提供方和对应进程接口。可移植原厂提供方，或能原样运行该提供方并隔离其进程权限的兼容环境，是接入条件。[已核对的服务 ABI](battery-63.md#原厂服务接口)

同机驱动 `battery_chg_callback` 的消息分发和跳转表确认，`0x10005` 消息 ID 3 对应适配器认证。数据长度位于 `0x90`，消息 ID 位于 `0x94`。首个 64 位结果位于 `0x10`，原厂取非零作为通过。驱动另行消费 `0x75` 作为认证就绪通知。宿主解码回归覆盖就绪通知、错误消息、异常长度、拒绝与通过。实际 23G90 认证请求、材料交付以及 ADSP 判决仍待接入和真机核对。[原厂 ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

现有探测路径用 GLINK 接收锁下的附件和传输代次判定会话有效性。相关 USB 事件和固件退出使附件代次变化，通道关闭或重置使原传输不可用。同一远端通道号重开也使用新代次。带认证请求的实际传输还需要在同一锁下保存请求代次并匹配唯一在途回复，超时或失效时关闭旧通道后再重试。

## 看门狗与保护输入

PLQ110 后续按设备树核对了通用 HAL 中各回调的实际可用性。板级结论见 [battery-65](battery-65.md#原厂充电泵职责)。

原厂 UFCS 监控周期为 500 ms。虚拟泵的 ADSP 子设备先读 MOS 工作状态，确认开启后才重发该工作状态。SC8517 的物理看门狗由物理驱动单独配置。同机物理驱动没有与 ADSP 子设备相同的续期回调。宿主状态机验证续期到期、单个在途续期、确认超时或失败和关断读回；真实 ADSP 续期发送、SC8517 启停及动态 PDO 调节尚未接入运行路径。[充电泵启停证据](battery-63.md#sc8517-与动态电流约束)

原厂 UFCS 温区策略读取 `COMM_ITEM_SHELL_TEMP`。原厂公共充电层在所需条件下使用 `shell_back`，并包含电池温度回退与补偿。同机 `horae_shell_temp.ko` 的指令确认 `/proc/shell-temp` 写入分区温度供热区读取。设备存在该端点，且 `shell_back` 返回 28714 m°C。温度模型仍需接入 23G90。SN28 已向电源策略发布两路电芯的最低和最高电压，分别可用于阻抗估算和电压保护；连接器 NTC 保持走现有独立保护链。[原厂公共充电层](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_comm.c)

动态限流的宿主决策取温控、功率曲线、MOS 阻抗、线材、源端和板级约束中的最低电流，按当前 PDO 步长量化。温度或测量失效、MOS 关闭、保护停机或会话替换都进入退出状态。模式 11 保持 5 V 能力探测。120 W 是适配器的标称能力上限，实际功率取决于当前约束。
