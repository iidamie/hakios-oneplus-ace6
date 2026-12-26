# battery-35 · PLQ110 PM8550VS USB 放电 GPIO

在 battery-34 的受保护 SDP 动作计划之后，接入原厂 USB 放电 GPIO 的硬件识别、只读状态和经过读回验证的写入接口。写入接口目前没有接入保护策略执行路径，`ace6_battmgr=6` 只探测 SPMI 通道和 GPIO 状态。

## 原厂依据

- 运行时设备树中的 `oplus,dischg-gpio = <0x6ae 0x06 0x00>` 指向 SPMI SID9 的 `pm8550vs_j`。本轮曾把控制器首个 GPIO 的地址和设备树驱动强度枚举当成 GPIO6 的寄存器值。[battery-42](battery-42.md) 根据原厂真机读回更正为 PPID `0x98d`、低驱动强度寄存器值 `1` 和输入输出模式。原厂配置使用 normal function、VIN0、无上拉下拉和推挽输出。
- 本机 `/vendor_dlkm/lib/modules/oplus_chg_v2.ko` 的 `oplus_chg_vb_get_usb_dischg_status` 反汇编显示原厂状态读取调用 `gpio_to_desc()` 与 `gpiod_get_raw_value()`。驱动因此把 GPIO `RT_STS` 作为实际电平，并与 `OUT_SOURCE_CTL` 锁存值分开检查。
- 实现使用公共 SPMI v7 arbiter 查找 PPID 和写入所有权。未获 AP 写入权时仍可读取观察通道，但写入接口拒绝操作。GPIO 身份、每个寄存器的 ACK 和读回以及最终实际电平都必须匹配。

## 实现范围

- 新增 PM8550 LV/MV GPIO 状态结构和原厂寄存器写入顺序，覆盖 VIN、pull、输出强度、方向、输出锁存和 enable。
- 新增 USB 放电 GPIO 的 SPMI 探测、快照、资源映射和释放，以及具备逐项 ACK／读回检查的设置函数。
- SDP 资格模式启动时只读取 PM8550VS GPIO6 的控制器身份、APID 所有者和当前 pinctrl 状态。实际充电器输出、Type-C、ICL、放电 GPIO 写入仍未连接。
- 现有 `Ace6SdpActuation.h` 仍负责保护计划。后续执行层必须在每个写入前检查温控、挂载代号和策略状态，并按原厂顺序执行，不能因单次 GPIO 写成功就认为放电已生效。

## 验证

- Clang 与 GCC ASan／UBSan 测试通过，检查 PM8550 GPIO 类型、原厂 pinctrl 状态、寄存器写入顺序、RT_STS 实际电平和错误读回拒绝。
- 电池、PMIC／GLINK、SN28、USB-C 温控、充电策略、SDP 动作计划、IOKit、SMC 和启动参数宿主回归通过。资格参数展开长度为 1021／1023 字节。
- 完整 XNU 编译并链接 103／103 个单元。内核大小 22,759,176 字节，SHA-256 为 `38c95756ead65b1ff5c1bca789b22439eb9b7f6f2f96cfa54a5afa49a6c1c3a4`。复用已记录的 System03、Boot、Stage1 与 Wi-Fi 输入，只生成内核，没有生成 XNUP 或执行真机验证。
- 尚待设备确认的项目包括 PM8550VS GPIO6 APID 与所有权、启动时真实 pinctrl/RT_STS 状态，以及 GPIO 观察通道生命周期。实际放电和恢复写入未验证，也没有在本轮执行。
