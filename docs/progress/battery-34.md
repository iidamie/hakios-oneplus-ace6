# battery-34 · PLQ110 SDP 保护动作协议计划

在 `battery-33` 温控资格状态机的基础上补齐原厂 Type-C 控制协议和 USB 温控保护动作顺序。该轮仍然不向实际充电器发送 SET，新增内容只生成经过保护条件审核的动作计划。

## 原厂协议

- OnePlus SM8750 的非 SOCCP 充电 HAL 通过 `USB_TYPEC_MODE` 属性 `0x33/0x16` 设置 Type-C 模式。原厂数组把 DRP、SNK、SRC 和 DISABLE 映射为 `0`、`1`、`2`、`3`。`USB_CID_STATUS` 的实时检测另走独立的 GET，不能用模式设置结果代替物理检测。
- 输入挂起使用 USB `INPUT_CURRENT_LIMIT` 的 `0`，恢复在原厂 HAL 中使用 `UINT32_MAX`。HakiOS 的动作计划保留原厂协议编码，但恢复路径要求经过策略重新计算的有界 ICL，防止把无限释放值当作安全恢复。
- 原厂 `oplus_usbtemp_dischg_action()` 的低电流路径先禁用 CC，等待 5 ms，预留快充状态切换的 10 ms，再挂起输入，等待 20 ms，最后驱动 USB 放电。SDP 没有快充切换，计划把前两个等待合并为 CC 禁用后的 15 ms。
- CC 支持的恢复顺序是确认温度恢复后解除放电、恢复 DRP、再解除输入挂起。每一步都必须检查应答和当前 attachment generation。原厂 5 分钟无 CC 备用阶段暂不接入。

## 实现边界

- `Ace6PmicControl.h` 新增 `ACE6_PMIC_SET_TYPEC_MODE`，使用已核对的 `0x33/0x16` 编码并拒绝 `0..3` 之外的值。
- `Ace6SdpActuation.h` 提供受保护的过热和恢复动作计划。过热计划要求 SDP、已检测到 Type-C、仍在同一挂载中且尚未放电。恢复计划要求新的挂载代号、热敏状态明确冷却、放电已通过读回确认开启，并再次通过电池包、策略和充电状态条件。恢复 ICL 限制在 `1..500 mA`。
- 计划接口不执行 GLINK SET、GPIO 写入或伪造读回。Type-C 检测、PM8550VS GPIO6 的所有权和电平读回、输入挂起读回、输出使能读回及恢复调度仍待接入后，才允许统一真机验证。

## 验证

- Clang ASan／UBSan PMIC 协议回归通过，覆盖 Type-C 四个原厂值、范围拒绝、分片回复和超时。
- Clang 的电池状态回归通过，新增动作顺序、等待时间、attachment generation、冷却条件和有界 ICL 测试。此前电池、ADC、NTC、温控、IOKit、SMC 和启动参数回归继续通过。
- 本轮没有生成 XNUP、没有启动 Darwin、没有向 PMIC、Type-C 或放电 GPIO 写入，也没有把动作计划启用到默认载荷。下一轮先接入硬件 readback，再集中验证保护动作和恢复。
