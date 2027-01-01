# battery-80 · USB 数据会话与 UFCS 握手

适用范围为 PLQ110 和 iOS 26.2（23G90）的 5 V UFCS 开发配置。

## 根因与源码依据

[battery-79](battery-79.md) 的 START 已获 ADSP 应答，随后等待 `0x71` 超时。同机 Android 的成功记录在应答后约 60 ms 收到 `0x71`。两端使用的 ADSP 固件包共 58 个文件，逐个核对 SHA-256 一致。

Ace 6 的 USB 工作线程只按 `USB_IN_STATUS` 决定启动 DWC3。battery-79 的 Wi-Fi 归档直接记录了故障顺序：记录 2320 在拔掉电脑后停机，2461 在换上原装充电器后成功重启 gadget 并配置端点，2465 判定充电器为类型 9，2472 等待握手超时。PLQ110 设备树将连接器接到 UCSI。原厂 `ucsi_partner_change()` 检查 USB 数据能力，纯充电连接使用 `USB_ROLE_NONE`。原厂 DWC3 停止 peripheral 时撤销 VBUS override 并通知 PHY 断连。此前的 Ace 6 数据会话条件缺少这一边界。[OnePlus UCSI](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/affd9c73e846c6a0e4c8d564f5baedd448a65570/drivers/usb/typec/ucsi/ucsi.c#L761-L801) · [OnePlus DWC3](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/affd9c73e846c6a0e4c8d564f5baedd448a65570/drivers/usb/dwc3/dwc3-msm-core.c#L7129-L7235)

## 实现

- 复用 PMIC 同一采样轮次确认的输入和适配器类型。DCP、BrickID 和 HVDCP 保持 gadget 停用。SDP、CDP 可重启数据会话。分类未知或样本过期时维持当前状态，避免单独的输入存在读数启动会话。启动阶段保留 PC 下载后立即枚举的能力。Type-C、PD 与 ACA 沿用现有数据兼容路径，完整 UCSI 数据角色接入仍待完成。
- USB 工作线程负责清空端点和事件、撤销 QSCRATCH VBUS override、检查 DWC3 halt 与 USB2 PHY suspend 读回。UFCS START 等待该结果。等待到期则结束探测，由已验证的 5 V 路径重新判定充电。

## 验证

- Clang 和 GCC ASan/UBSan 的 DWC3 宿主集成用例各通过 133 项，覆盖漏掉拔线事件、纯充电器换接时停机、未知分类维持状态、CDP 恢复、PHY 读回失败和 DMA 生命周期。
- 两套编译器的电池回归均通过，覆盖 UFCS START 延迟至 USB 停机、停机未确认时安全退出、附件和通道切换、SDP、DCP、QC、SN28、USB 温控、IOKit 发布以及每种编译器 1,367 项 UFS 用例。
- 23G90 完整内核构建 105/105，Windows 和 WSL 的 XNUP 回读通过。本轮只更换内核，复用 System03、Boot、Stage1、Wi-Fi 和辅助 APFS。展开 cmdline 为 1022/1023 字节，保留 5 V 探测和手动五指返回。
- PLQ110 的 23G90 RAM 启动后，换上原装充电器时 DWC3 保持停机。首次提供方请求因固件报告输入消失而取消，确认输入重新接通后，下一次请求完成交付和正常退出。ADSP 确认供应并收到 `0x71` 握手通知，随后读回适配器身份并进入独立认证阶段。认证应答声明 1 字节，当前解码器按 8 字节下限拒绝，本轮未取得有效判决。
- ADSP 退出和 SC8517 关断读回通过。安全交回 5 V DCP 后的 ICL 请求与读回均为 2 A。Wi-Fi 留存 3,550 条连续记录。换接前和接回电脑后，USB 分别通过双向各 65,536 字节校验。USB 退出日志确认手动五指返回，Android 完成启动，SN28Z729 重新绑定。
