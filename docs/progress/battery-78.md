# battery-78 · UFCS 5 V 会话认证

模式 12 通过 Android ELF 兼容层按需运行 PLQ110 同机原版 `ufcsd`。launchd 进程打开专用 Darwin 字符设备后降权至 `mobile`，待驱动发出请求再初始化 AArch64 执行环境。客体仅能通过已打开的 `/dev/ufcs_dev` 执行该协议指定的读和固定长度 ioctl。每次打开仅处理一笔请求。提供方数据直接交给电池 worker 并在消费或取消后清除。发布配置仍使用原来的默认值。

## 原厂行为与运行时保护

- 安装模块的 `oplus_chg_adsp_ufcs_verify_adapter` 在 `0x214514` 至 `0x214570` 组装 44 字节请求。消息 ID 3，材料长度及缓冲区分别位于 `0x18` 与 `0x1c`。PLQ110 原厂先供应材料，再在原厂适配器握手及 `0x75` 就绪事件后发起会话认证。前一次应答仅确认供应流程已经完成。后一条匹配附件与 GLINK 代次的应答提供判决。[原厂提供方 ABI](../analysis/battery-63.md) · [ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)
- 电池 worker 在认证前核对电池认证、SOC 和三路 BTB 温感，保留连接器独立保护。附件变更、通道替换、退出、端点提前关闭及超时使旧请求失效。确认 SC8517 的 MOS 关闭和 watchdog 寄存器回到原厂关断状态后才能进入探测或完成交接。保留持有泵所有权时的关断、读回和失败重试。[原厂关断](../analysis/battery-69.md#sc8517-停止和交接)
- 本轮保持 5 V 认证范围。高功率入口仍需要外壳温度、完整功率曲线、实际 PDO 调节及 SC8517 持续工作证据。同机 Android 的 92.898 秒运行窗口内未观测到周期性的 watchdog 寄存器写入。采样时第三方模块状态未确认，持续服务机制仍待确认。[物理看门狗证据](../analysis/battery-67.md#物理看门狗)

## 验证结果

Clang 和 GCC ASan/UBSan 均通过 UFCS 桥接、会话取消、应答和保护回归。同机原版 `ufcsd` 在宿主完成一次材料提交并正常退出，错误长度命令被拒绝，缺端点重试和原版退出用例继续通过。宿主端点只记录 ioctl 已调用。真实适配器判决需由设备 ADSP 返回。两套编译器分别通过 1,367 个 UFS 用例。23G90 内核编译并链接 105 个单元，ARM64 用户态链接签名检查通过。

`battery-78-r2` 在 PLQ110 的 23G90 上发布认证端点，Wi-Fi 接收端记录了连续编号的 3,267 条记录。换上原装充电器后，驱动识别有线类型 9、子类型 0，随后在首次 SC8517 读回前命中引脚所有权检查，未进入材料请求或 ADSP 判决。换回电脑后 USB 重新枚举，前后各完成双向 65,536 字节校验。退出控制台确认五指返回，Android 完成启动，SN28Z729 重新绑定。

原厂运行时确认 GPIO206/207 归 `9a0000.i2c` 所属 pinctrl 节点。Sun TLMM 第 11 位表示 eGPIO 能力，第 12 位表示普通 GPIO 或 GENI 路径的 AP 所有权。旧判定拒绝了两个位中的任意一个，包括原厂允许的两位同时置位状态。修正后的 I²C 层保留这两个位，拒绝非 AP、冲突复用、GPIO 驱动输出和不可读寄存器。首轮日志记录了旧判定的合并错误，现场未读到触发该错误的 GPIO 控制寄存器原值。`battery-78-r3` 已完成双编译器回归与完整内核构建，并用于 r4 真机测试。[Linux AP 所有权处理](https://code.googlesource.com/linux/torvalds/linux/+/23eb7901811a06805ec7d6e766dd82f083d03204/drivers/pinctrl/qcom/pinctrl-msm.c)

## battery-78-r4 真机结果

PLQ110 的 23G90 从 RAM 启动，认证设备已发布，按需宿主进入等待状态。换上原装充电器后，驱动识别有线类型 9、子类型 0，完成 ADSP 和 SC8517 的预检并发出提供方请求。随后的遥测记录显示，提供方阶段返回 `ECANCELED`。客体达到 40,000 次系统调用上限后被终止，现场没有收到 ADSP 供应确认或本次附件的认证判决。驱动回到普通 5 V DCP，最终输入限流请求及读回均为 2 A。

Wi-Fi 接收端保存了 3,012 条连续编号记录，覆盖充电器换接。首次连接和接回电脑后均完成 USB 双向各 65,536 字节校验。校验过 CRC 的退出日志确认五指返回，Android 启动完成，SN28Z729 重新绑定。

## battery-78-r5 取消路径修复

兼容层先前在提供方提交前拦截第二次客体读取并返回 `EAGAIN`，使收到取消的原版 `ufcsd` 无法读到内核的退出命令。现在第二次读取由字符设备处理。请求等待应答时阻塞，提交或取消后唤醒，并发送一次退出命令。取消后仍拒绝迟到的 ioctl，宿主单独报告客体已退出，且返回失败状态。内核在提供方阶段记录传输、会话、保护或端点导致的不同退出原因，具体触发 r4 取消的条件仍需确认。

Clang 和 GCC 的 ASan/UBSan 回归均通过，同机原版客体在测试端点上覆盖提交成功、撤销后正常退出及错误命令。两套编译器分别通过 1,367 个 UFS 用例，23G90 内核编译并链接 105 个单元，ARM64 宿主签名检查通过。r5 继续使用 5 V 模式和 r4 的启动参数。

PLQ110 的 23G90 真机在换上原装充电器后识别为类型 9、子类型 0。提供方收到请求后因会话代次变化被取消，合并事件掩码为 0x4。原版 ufcsd 已正常退出，普通 5 V DCP 恢复至 2 A 输入限流，请求值和读回一致。Wi-Fi 保存了 3,405 条连续记录，换接充电器前和接回电脑后均通过 USB 双向各 65,536 字节校验。退出日志确认五指返回、Android 启动及 SN28Z729 重新绑定。提供方取消发生在 ADSP 供应确认和本次附件的认证判决之前。

## battery-78-r6 通知映射修复

OnePlus 源码与 PLQ110 安装模块的 battery_chg_callback 跳转表一致。0x68 和 0x69 分别设置、清除测试模式位。0x73 进入请求停泵的分支，原厂在协议仲裁选中 VOOC 时跳过 UFCS 退出通知。0x7e 调度复位处理，原厂延迟 500 ms 后发出退出通信事件。Ace 6 此前把 0x68、0x73 和 0x7e 全部映射为 0x4，并据此使当前请求失效。r5 的记录无法还原实际原始通知码。[OnePlus 通知分发](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L3477)

模式 12 的会话解码现在保留 0x68 和 0x69 到达时的会话和在途应答。关泵通知 0x73 与复位通知 0x7e 使用独立标志，并在接收端留下原始码。两者仍使原请求失效，丢弃旧应答，并交由既有退出和关断路径处理。模式 12 继续限制在 5 V。

Clang 和 GCC ASan/UBSan 均通过 PMIC 接收回归，覆盖测试模式通知与在途 GET 并存、关泵和复位导致的旧应答作废，以及通道重建后的新应答保留。既有 UFCS 关断、保护、SDP、DCP、QC 和电池发布回归通过。两套编译器分别通过 1,367 个 UFS 用例。23G90 内核编译并链接 105 个单元，复用已核对摘要的 Wi-Fi 对象。

## battery-78-r6 真机结果

PLQ110 从 RAM 启动 23G90，原版 `ufcsd` 宿主进入等待。换接原装充电器后识别为类型 9、子类型 0，通过 SC8517 空闲检查并发出提供方请求。下一段遥测记录了原始关泵通知 `0x73`，与提供方因会话代次变化被取消对应。`ufcsd` 正常退出，普通 5 V DCP 继续充电，输入限流请求及读回均为 2 A。一笔后续状态样本报告输入 5.196 V、1.978 A，电池净电流为 +810 mA。

固件发出 `0x73` 的原因仍待确认。取消发生在 ADSP 供应确认之前，本次未取得适配器认证判决。`0x68`、`0x69` 和 `0x7e` 的独立路径仍以宿主回归为验证依据。

Wi-Fi 接收端保存了 2,893 条连续编号记录，覆盖换接原装充电器及回退。接收端启动后曾超时并续传，原始控制台游标存在覆盖缺口，末次超时后的重连和退出由 USB 单独核对。换接前和接回电脑后均通过 USB 双向各 65,536 字节校验。通过 CRC 校验的 USB 退出日志确认五指返回，Android 完成启动，SN28Z729 重新绑定。

## battery-78-r7 停泵语义修复

r6 的 Wi-Fi 记录在序号 2853 发出提供方请求，2854 收到 `0x73` 并因会话代次变化取消请求。桌面启动阶段和物理拔线时也收到过相同通知。OnePlus HAL 在收到 `BC_UFCS_DISABLE_MOS` 时调度停泵。PLQ110 安装模块的 `oplus_ufcs_plat_notify_exit_work` 在 `0x6aa14` 进入函数，在 `0x6aa30` 选择 `CP_SET_WORK_START`，在 `0x6aa44` 传入 `false` 后调用。该工作项只请求关闭充电泵。Ace 6 把停泵消息计入附件代次推进条件，导致已经确认泵处于关断状态的 5 V 探测被提前取消。ADSP 发送该通知时的内部条件仍未确认。[OnePlus HAL 分发](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L3497)

`0x73` 现在只报告停泵。驱动持有泵时先执行 SC8517 关断和读回，再按原有流程交接电源。宿主验证的 PDO 执行器也会停止正在处理的调节。5 V 探测在泵处于关断状态时保留当前提供方请求。物理拔插、固件复位和 GLINK 通道替换继续作废旧请求和应答。

Clang 和 GCC ASan/UBSan 均通过 UFCS 提供方、在途应答、停泵、关断交接及 SDP、DCP、QC 回归，两套编译器分别通过 1,367 个 UFS 用例。完整 23G90 内核编译并链接 105 个单元。

PLQ110 的 23G90 真机在原装充电器接入后再次收到 `0x73`。原版 `ufcsd` 提交并正常退出，验证了停泵通知引发的提前取消已修复。随后 ADSP 供应阶段的应答经内核解码返回 `EPROTO`。遥测未保留应答的长度字段，无法判定它属于哪种格式。本轮没有进入握手或取得适配器认证判决。5 V DCP 回退成功，输入限流请求值和读回均为 2 A。

Wi-Fi 接收端保存了 3,531 条连续编号记录。接入原装充电器前和接回电脑后，USB 双向各 65,536 字节校验均通过。通过 CRC 校验的退出日志确认五指返回。Android 启动完成，SN28Z729 重新绑定。

## battery-78-r8 供应应答修复

r7 的接收路径仅在一条 152 字节的应答匹配 owner、type、opcode 和消息 ID 3，且声明数据长度小于 8 或大于 128 字节时，才在供应阶段返回 EPROTO。原厂 HAL 和 PLQ110 安装模块的 battery_chg_callback（0x1fbd64–0x1fbd9c）允许声明长度为 1 至 128 字节。同机 Android 启动日志确认，消息 ID 3 返回认证值 0 时，原厂仍报告材料供应完成。r7 未留下声明长度，具体命中哪条分支需用 r8 真机日志确认。[原厂 HAL 接收函数](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L955)

PMIC 请求现在分别记录供应和认证阶段。供应确认校验帧头、消息 ID 和长度，只允许状态机继续 5 V 协商。认证阶段仍在握手和 0x75 之后单独读取判决，保留原判决长度校验、附件和通道代次检查、迟到回复的排空，以及 SC8517 和温度保护。开发载荷记录供应应答声明长度及结果，认证判决格式错误时也记录声明长度。

Clang 和 GCC ASan/UBSan 均通过，包括短供应应答、零长度、超过 128 字节、错误消息 ID、阶段误读、附件变化、短判决拒绝及 SDP、DCP、QC 回归。两套编译器各通过 1,367 个 UFS 用例。23G90 内核编译链接 105 个单元。

PLQ110 从 RAM 启动 23G90 后，初次连接电脑完成双向各 65,536 字节 USB 校验。换接原装充电器后，Wi-Fi 遥测确认原版 ufcsd 提交并正常退出。ADSP 供应回复实际声明 1 字节，r8 接受并进入后续协商，确认了 r7 的长度误判。

START 应答到达后，状态机在 WAIT_HANDSHAKE 阶段记录 `error=89`（XNU 的 `ECANCELED`）。后续复核确认是会话取消，无法凭这条日志判断固件是否发送了握手通知。随后 SC8517 关断和 ADSP 退出读回完成，普通 5 V DCP 输入限流请求及读回均为 2 A。本次仍未取得适配器认证判决。原厂安装模块在 START 应答后轮询 12 次，每次间隔 10 ms。

Wi-Fi 接收端保存了 4,706 条连续记录，覆盖充电器换接。接回电脑后，Windows 识别运行时 USB，双向各 65,536 字节校验通过。Android 随后完成启动，SN28Z729 重新绑定。此次未捕获五指退出标记。

## battery-78-r9 板级 VOOC PHY 路由修正

PLQ110 原厂设备树在 `oplus,vooc` 节点设置 `oplus,voocphy_support = <2>`。同机 `oplus_chg_v2.ko` 的 `oplus_vooc_probe` 读取该值，`oplus_vooc_get_voocphy_support` 返回对应字段。`oplus_adsp_voocphy_enable` 在 `0x1f2fe8` 调用该 getter，并在 `0x1f2fec` 至 `0x1f2ff0` 检查类型是否为 1。只有类型 1 才向 ADSP 发送 `USB_VOOCPHY_ENABLE`。逻辑切换入口使用 `oplus,adsp_dpdm_switch`，仍遵守板级 PHY 类型检查。[原厂 HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L2377)

同机原厂 Android 换接原装充电器时，追踪保留全部 714 条记录。协议仲裁选择 UFCS 后直接发送 `0x33/0x36/1`，启动和退出期间均无 `0x33/0x10/0`。START 在 2.17 ms 后应答，随后 60.34 ms 收到 type 2、16 字节的 `0x71`，再过 102.65 ms 收到 `0x75`。原厂在握手前和拔线后也发出 `0x73`。r8 在握手前额外写入 `0x33/0x10/0`，并把同一写入用作退出交接。现场追踪与安装模块共同确认了这个板级路由差异。

r9 用 START 建立会话，并在 START 排入传输队列后保留所有权。确认超时、回复被拒绝或发生拔线时，仍须确认 ADSP 会话已退出、MOS 及 SC8517 处于关断状态、输入和 VBUS 读回有效，才交回普通充电。保留 5 V 探测、真实握手和独立认证判决。移除板级多余写入后能否恢复 HakiOS 握手，待 23G90 真机验收。

Clang 和 GCC ASan/UBSan 均通过，包括 START 拒绝、超时后的关断交接和既有 UFCS、SDP、DCP、QC 回归。两套编译器各通过 1,367 个 UFS 用例。23G90 内核编译并链接 105 个单元。载荷只替换内核，复用 System03、Boot、Stage1、Wi-Fi、辅助 APFS 及原启动参数，Windows 和 WSL 回读均通过。

PLQ110 从 RAM 启动 23G90，首次 USB 双向各 65,536 字节校验通过。Wi-Fi 遥测记录了认证端点就绪、原装充电器识别为类型 9、原版 `ufcsd` 提交后正常退出，以及 ADSP 接受 1 字节供应回复。START 应答后，r9 仍在 WAIT_HANDSHAKE 阶段记录 `ECANCELED`。现场还收到 `0x73`，该事件在充电泵已关断时不触发会话取消。随后 SC8517 关断和 ADSP 退出读回完成，普通 5 V DCP 输入限流请求及读回均为 2 A。未观察到可用握手或认证判决。

原厂 `oplus_plugin_irq_work()` 先查询 `USB_IN_STATUS`，确认输入从有到无时才清除 UFCS 握手及就绪状态。原厂追踪在同一次原装充电器插入期间观察到多次 `BC_PLUGIN_IRQ`，其中一次在 `0x71`、`0x75` 之后。Ace 6 的通知接收层目前会直接用 `0x57` 及其他 Type-C 状态提示推进附件代次。r9 记录了 WAIT_HANDSHAKE 取消，但未保存触发取消的分支和原始通知码。应核对取消原因、通知和实际输入状态，保留真实拔插、保护和 GLINK 通道更换触发的失效语义。[原厂插拔处理](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c#L6172)

Wi-Fi 保存了 4,929 条连续编号的遥测记录。换接前和接回电脑后均通过 USB 双向各 65,536 字节校验。随后 Android 启动完成，SN28Z729 重新绑定。USB 和 Wi-Fi 归档中均未捕获五指触发标记。
