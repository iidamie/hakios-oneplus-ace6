# battery-03 · PLQ110 双电芯电量计

Ace 6 的 SN28Z729 电量计以独立线程采样，启用参数为 `ace6_battmgr=2`。固定的 `DA_STATUS1` 读事务在 `0x3e` 写入小端子命令 `0x0071`，STOP 后等待 1 ms，再读取两字节回显和两路小端电芯电压。整包电压来自标准字 `0x08`，SOC 来自 `0x2c`。每次采样完成后恢复 GPIO66/67，只有完整且校验通过的样本才更新电源属性。命令及电芯顺序依据 PLQ110 原厂模块和 OnePlusOSS 驱动。[原厂证据](../analysis/battery-02.md)

Darwin 电源源节点的 `Voltage`、`Ace6Cell1Voltage`、`Ace6Cell2Voltage` 分别报告整包与两路电芯的 mV。SOC 直接发布为 0–100%。PMIC GLINK 继续提供 USB 在线状态和适配器遥测，实际充电状态待接入可靠来源。K90 的电量计与供电链路划分用于对照，NX789J 的 Qualcomm GET 路径用于核对 PMIC 遥测。[K90](https://github.com/iola1999/hackios-redmi-k90-annibale) · [NX789J](https://github.com/GIT-LINCC/nx789j-hakios-ios26)

## 验证

Clang 和 GCC 各通过 329 项 SN28 事务测试、20 项电源契约测试、37 个公共电池驱动场景，以及 PMIC GET／GLINK 回归，均启用 ASan 和 UBSan。覆盖回显重试、NACK、仲裁丢失、时钟超时、GPIO 恢复、SOC 端点、不完整样本和旧版报告结构。23G90 的 100 个编译单元均已链接。

XNUP 回读确认，载荷复用 `battery-01` 的 System03、Boot、Stage1、辅助卷及 Wi-Fi 工件。更换内核后，启动参数仅将 `ace6_battmgr=1` 改为 `ace6_battmgr=2`，展开长度仍为 1020 字节，保留五指返回。待真机集中核对两路电芯、整包、SOC 与可见电量，复验 USB 重新插拔、五指返回及 Android 恢复。
