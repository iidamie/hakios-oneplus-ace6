# battery-03 · PLQ110 双电芯电量计

Ace 6 的 SN28Z729 电量计以独立线程采样，启用参数为 `ace6_battmgr=2`。固定的 `DA_STATUS1` 读事务在 `0x3e` 写入小端子命令 `0x0071`，STOP 后等待 1 ms，再读取两字节回显和两路小端电芯电压。整包电压来自标准字 `0x08`，SOC 来自 `0x2c`。每次采样完成后恢复 GPIO66/67，只有完整且校验通过的样本才更新电源属性。命令及电芯顺序依据 PLQ110 原厂模块和 OnePlusOSS 驱动。[原厂证据](../analysis/battery-02.md)

Darwin 电源源节点的 `Voltage`、`Ace6Cell1Voltage`、`Ace6Cell2Voltage` 分别报告整包与两路电芯的 mV。SOC 直接发布为 0–100%。PMIC GLINK 继续提供 USB 在线状态和适配器遥测，实际充电状态待接入可靠来源。K90 的电量计与供电链路划分用于对照，NX789J 的 Qualcomm GET 路径用于核对 PMIC 遥测。[K90](https://github.com/iola1999/hackios-redmi-k90-annibale) · [NX789J](https://github.com/GIT-LINCC/nx789j-hakios-ios26)

## 验证

Clang 和 GCC 各通过 329 项 SN28 事务测试、20 项电源契约测试、37 个公共电池驱动场景，以及 PMIC GET／GLINK 回归，均启用 ASan 和 UBSan。覆盖回显重试、NACK、仲裁丢失、时钟超时、GPIO 恢复、SOC 端点、不完整样本和旧版报告结构。23G90 的 100 个编译单元均已链接。

XNUP 回读确认，载荷复用 `battery-01` 的 System03、Boot、Stage1、辅助卷及 Wi-Fi 工件。更换内核后，启动参数仅将 `ace6_battmgr=1` 改为 `ace6_battmgr=2`，展开长度仍为 1020 字节，保留五指返回。

### PLQ110 · iOS 26.2 23G90 真机

使用内核 `a8f480fd` 完成一次 RAM 启动，采集 86 份 CRC 校验通过的控制台快照。本轮通过启动阶段的电量计读数、USB 数据传输和五指返回验收，持续采样未通过。

| 项目 | 本轮结果 |
| --- | --- |
| 电芯 1 和电芯 2 | 五组留存样本中，电芯 1 为 4378–4412 mV，电芯 2 为 4378–4412 mV。例如第 3 组分别为 4395 和 4396 mV。 |
| 整包电压 | 独立寄存器读得 8756–8824 mV，第 3 组为 8790 mV。五组整包电压与当组两芯和相差至多 1 mV。 |
| SOC | 五组均为 92%，与启动前 Android `dumpsys battery` 显示一致。iOS 界面电量未独立确认。 |
| USB | 运行态双向各 65,536 字节校验通过。PMIC 在启动后由离线变为 SDP 在线，报告 4.643 V／1.484 A。本次没有记录到枚举后的完整拔插变化。 |
| 五指返回 | 控制台记录五指长按 1500 ms。电量计退出时为 `live=0 safe=1`，随后 Android 完成启动。启动后的 pstore 未提供额外退出日志。 |

第 12 组有效样本之后出现持续的 `XgBusy`，已记录的失败计数至少为 36。每条失败摘要均确认 GPIO 已恢复。超过 60 秒未获得有效样本后，公共电池层将温度标记为未知。`XgBusy` 可由 START 或 STOP 阶段读取到 SDA 低电平触发，现有日志未区分两者。下一步应定位故障发生的事务阶段，并确认释放 SDA 后的引脚状态及总线归属。
