# battery-78 · UFCS 5 V 会话认证

模式 12 通过 Android ELF 兼容层按需运行 PLQ110 同机原版 `ufcsd`。launchd 进程打开专用 Darwin 字符设备后降权至 `mobile`，待驱动发出请求再初始化 AArch64 执行环境。客体仅能通过已打开的 `/dev/ufcs_dev` 执行该协议指定的读和固定长度 ioctl。每次打开仅处理一笔请求。提供方数据直接交给电池 worker 并在消费或取消后清除。发布配置仍使用原来的默认值。

## 原厂行为与运行时保护

- 安装模块的 `oplus_chg_adsp_ufcs_verify_adapter` 在 `0x214514` 至 `0x214570` 组装 44 字节请求。消息 ID 3，材料长度及缓冲区分别位于 `0x18` 与 `0x1c`。PLQ110 原厂先供应材料，再在原厂适配器握手及 `0x75` 就绪事件后发起会话认证。前一次应答仅确认供应流程已经完成。后一条匹配附件与 GLINK 代次的应答提供判决。[原厂提供方 ABI](../analysis/battery-63.md) · [ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)
- 电池 worker 在认证前核对电池认证、SOC 和三路 BTB 温感，保留连接器独立保护。附件变更、通道替换、退出、端点提前关闭及超时使旧请求失效。确认 SC8517 的 MOS 关闭和 watchdog 寄存器回到原厂关断状态后才能进入探测或完成交接。保留持有泵所有权时的关断、读回和失败重试。[原厂关断](../analysis/battery-69.md#sc8517-停止和交接)
- 本轮保持 5 V 认证范围。高功率入口仍需要外壳温度、完整功率曲线、实际 PDO 调节及 SC8517 持续工作证据。原厂 92.898 秒稳定运行窗口内未观测到周期性的 watchdog 寄存器写入，其持续服务机制仍待确认。[物理看门狗证据](../analysis/battery-67.md#物理看门狗)

## 验证结果

Clang 和 GCC ASan/UBSan 均通过 UFCS 桥接、会话取消、应答和保护回归。同机原版 `ufcsd` 在宿主完成一次材料提交并正常退出，错误长度命令被拒绝，缺端点重试和原版退出用例继续通过。宿主端点只记录 ioctl 已调用。真实适配器判决需由设备 ADSP 返回。两套编译器分别通过 1,367 个 UFS 用例。23G90 内核编译并链接 105 个单元，ARM64 用户态链接签名检查通过。

`battery-78-r2` 在 PLQ110 的 23G90 上发布认证端点，Wi-Fi 接收端记录了连续编号的 3,267 条记录。换上原装充电器后，驱动识别有线类型 9、子类型 0，随后在首次 SC8517 读回前命中引脚所有权检查，未进入材料请求或 ADSP 判决。换回电脑后 USB 重新枚举，前后各完成双向 65,536 字节校验。退出控制台确认五指返回，Android 完成启动，SN28Z729 重新绑定。

原厂运行时确认 GPIO206/207 归 `9a0000.i2c` 所属 pinctrl 节点。Sun TLMM 第 11 位表示 eGPIO 能力，第 12 位表示普通 GPIO 或 GENI 路径的 AP 所有权。旧判定拒绝了两个位中的任意一个，包括原厂允许的两位同时置位状态。修正后的 I²C 层保留这两个位，拒绝非 AP、冲突复用、GPIO 驱动输出和不可读寄存器。首轮日志记录了旧判定的合并错误，现场未读到触发该错误的 GPIO 控制寄存器原值。`battery-78-r3` 已完成双编译器回归与完整内核构建，新判定与真实 ADSP 认证待集中复验。[Linux AP 所有权处理](https://code.googlesource.com/linux/torvalds/linux/+/23eb7901811a06805ec7d6e766dd82f083d03204/drivers/pinctrl/qcom/pinctrl-msm.c)
