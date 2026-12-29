# battery-55 · PLQ110 5 V DCP 充电

## 实现与来源

依据同机原厂充电模块反编译及运行时设备树，接入普通 DCP 类型、subtype 覆盖、5 V／10 W 输入预算、温区 FCC、显示状态投票和原厂 AICL 阶梯。SDP 与 DCP 共用认证、CV/FV、保护资格及有线充电执行链。[协议与保护分析](../analysis/battery-55.md)

增加显式打包选项 `--battery-dcp-policy`，选择 `ace6_battmgr=8`。AICL 在 500 mA 启动负载下探测，逐档等待并读取 collapse／VBUS，最终单独读取有效 ICL。输入事件、保护失效与通信失败撤销当前探测，并执行输出关闭与输入挂起。

接入原厂正常协议的过热 CC 关闭、输入挂起、GPIO 放电和冷却恢复执行器。按同机模块修正 Type-C 恢复 wire 值及 GET／SET 语义，恢复失败保留保护状态，重新资格检查后才允许启动充电。

## 宿主验证

- Clang 与 GCC ASan／UBSan 通过 SPMI、GPIO6、ADC5、PMIC、SN28 GENI、IOKit 发布和既有 SDP 回归。
- DCP 用例覆盖所有阶梯及回退、有限重试、subtype 拒绝、协议切换、USB 事件与认证撤销、最终 ICL 读回、保护失败重试及恢复中复热。
- UFS 回归共 1339 项，Clang 与 GCC 均通过。SDP 和 DCP 两个策略模式均读取有效的原厂 CV 记录，并拒绝无效记录或分区。其余电池模式不访问充电记录所在 LUN。
- 23G90 内核完整编译链接通过 104／104 单元，核对已验证的 Wi-Fi 对象摘要。

## 构建与验收

候选包复用 System03、Boot、Stage1 和已验证的 Wi-Fi 遥测辅助卷。启动参数仅将电池模式由 7 改为 8，展开长度保持 1021／1023 字节，`loader_return_after=0`。完整命令、输入和源码摘要、载荷读回结果保存在本地构建记录。

### 首次启动

PLQ110、System03、23G90。USB 双向各 65,536 字节通过，设备采集到电池实测值、真实认证结果与双路温感。电脑接线识别为 SDP，但 UFS 初始化仅在模式 7 读取原厂 CV 记录。模式 8 的充电策略因此报告 `CV record=0`、`blocked=0x80`，输出保持关闭。

遥测首次连接超时后自动重连，最终收到连续记录 1～3135，包括内核记录和电池快照。设备返回 Android 并重新绑定 SN28Z729，iOS 退出记录显示 Data 刷盘成功。

### CV 记录修正版 `battery-55-r2`

UFS、充电策略和 SN28 认证使用同一个策略模式判定。`battery-55-r2` 只替换首次载荷的内核，复用相同启动参数及其他条目。

PLQ110、23G90 冷启动确认 `charge CV record present=1`，充电策略读取 4510 mV 单芯 FV 和 120 mV VCT。电脑 USB 识别为 SDP，认证和双路温感有效，资格检查 `blocked=0`。PMIC ICL 读回 500 mA、输出使能为 1，CHGR 进入恒流，用户态读到 `IsCharging=1`。该阶段有净放电样本，与电脑端 500 mA 输入受限的场景相符。运行态 USB 双向各 65,536 字节通过，Wi-Fi 收到内核日志和电池快照。

换接原厂充电器时，Wi-Fi 捕获了拔线、5.25 V 接入和 `type=9 / subtype=0`。双路温感更新后，DCP 资格检查通过，策略请求 2000 mA ICL、2200 mA FCC。500 mA 起步使能后，首个 AICL SET 完成调用返回 `EINVAL`，执行器关闭输出。保留的电池样本未确认 DCP 充电。设备已返回 Android 并重新绑定电量计。

### 应答修正版 `battery-55-r3`

真实 PMIC 传输要求 SET 应答传入空样本指针，GET 才接收样本。宿主模拟此前漏检了这个契约。收紧模拟后，复现了 AICL 首个 SET 和过热执行器两个调用错误。两处均按事务类型取应答，Clang/GCC ASan／UBSan 和 104 单元完整构建通过。

### PLQ110 真机复测

复测使用相同 r3 载荷和 23G90 System03。启动时 USB 双向各 65,536 字节通过。用户换接原厂充电器，Wi-Fi 捕获 `type=9 / subtype=0` 和两次完整 AICL 阶梯，最终 ICL 请求与读回均为 2000 mA，探测 VBUS 约 5.23～5.26 V。充电策略请求 FCC 2200 mA、FV 4510 mV，CHGR 进入恒流且输出使能，IOKit 报告 `IsCharging=1`。后续重插探测还观察到 1200、1500 mA 回退及读回。FCC 属性读回仍为 6500 mA，独立硬件配置读回待补验。

复测遥测数据库完整性检查通过，连续序号 1～4733，共 390 份电池快照。其间 223 份为 DCP 恒流且电量计电流为正的样本，最高净充电电流 613 mA，正向充电样本的输入电流最高 1481 mA，SOC 由 87% 恢复到 88%。

换回电脑后 Windows 报告设备描述符请求失败，错误代码 43，运行态 fastboot 无法枚举。Wi-Fi 和电池遥测仍运行，PMIC 在部分电脑接线期间报告原始类型 9。更换 USB 接口后仍异常，用户手动返回 Android 后恢复正常，ADB 确认启动完成，SN28Z729 重新绑定且 Android 报告 Charging。当前证据尚不能确定 USB 控制器、PHY 或充电类型检测之间的具体故障链路。下一步需要通过 Wi-Fi 记录 DWC3 detach/reset/connect-done、EP0 状态及端点命令结果，关联 PMIC 输入和类型变化。

本轮确认原厂充电器的 DCP 实际充电及 AICL 有效限流。换回电脑的 USB 枚举恢复、独立硬件 FCC 读回、物理过热保护和原厂 cooldown 等级映射仍待验收。保留显式开发模式 8。

后续 `usb-reenum-01` 的 r3 载荷验证了原厂充电器换回 Windows 主机后的重新枚举及双向传输。[USB 真机验收](usb-reenum-01.md#r3-真机验收)

`battery-56` 补验了独立硬件 FCC。原厂充电器进入 DCP 恒流后，2200 mA 请求收到应答，SID 7 `0x2656` 读回 `0x2c`（2200 mA）。同轮再次通过双向 USB 和五指返回。[硬件 FCC 真机结果](battery-56.md#plq110-真机结果)
