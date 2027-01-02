# 一加 Ace 6 更新日志

## 开发中 UFCS 能力识别

- 使用 PLQ110 原厂 ADSP 接入 UFCS 握手、设备信息、PDO 和退出确认。宿主回归与内核构建通过。原装适配器真机验收及高功率充电待完成。[验证范围](docs/progress/battery-59.md)
- 读取线材 e-marker、扩展功率和 ADSP MOS 状态。固件 MOS 在探测中开启时，确认关闭后恢复普通 DCP AICL。[验证范围](docs/progress/battery-60.md)
- 通过 GENI SE8 读取物理 SC8517，确认两路充电硬件状态后交接 DCP，并记录 PDO、线材和适配器共同约束的源端上限。宿主回归与内核构建通过，真机验收待完成。[验证范围](docs/progress/battery-61.md)
- UFCS 探测与 DCP 交接分别确认 ADSP MOS 和物理 SC8517 状态，退出时核对输入存在位及 VBUS。附件变化会使旧快照作废，退出未确认时拒绝热交接。[验证范围](docs/progress/battery-62.md)
- 增加 SC8517 BYPASS 启停、物理 watchdog 与 MOS 阻抗电流投票的宿主覆盖。高功率路径待接入原厂认证提供方和动态保护执行链。[验证范围](docs/progress/battery-63.md)
- 修复 UFCS 在 DP/DM 准备阶段中断时的电源交接，并使已替换通道上的探测结果失效。增加认证判决、看门狗续期、动态限流和保护退出的宿主回归。[验证范围](docs/progress/battery-64.md)
- 修复 UFCS 关断跨附件与通道代次的问题。宿主回归覆盖 SC8517 看门狗配置读回及原厂外壳温度降额。[验证范围](docs/progress/battery-65.md)
- 接入 PLQ110 电池座、USB 座及充电 MOS 的 ADC5 温感，并在宿主验证 80 °C 启动门槛和连续超限停机。[验证范围](docs/progress/battery-66.md)
- 接收原厂 ADSP power-ready 通知，增加 PLQ110 BYPASS 启动与 OnePlus 动态电流请求的宿主回放。[验证范围](docs/progress/battery-67.md)
- UFCS 探测按附件和通道代次校验 PMIC 应答，增加两段 PDO 写入、部分失败与安全退出请求的宿主回归。[验证范围](docs/progress/battery-68.md)
- UFCS 电池 worker 按原厂计数保护三路 BTB 温感，停机后限制普通充电 ICL。接入持有 SC8517 时的关断读回与退出交接。[验证范围](docs/progress/battery-69.md)
- 增加 5 V UFCS 会话认证配置，按需运行同机原版 `ufcsd`，由 ADSP 确认当前附件的认证结果，并核对 SC8517 看门狗关断状态。[验证范围](docs/progress/battery-78.md)
- 修复 UFCS 请求撤销后客体反复读取，以及停泵通知误撤销 5 V 探测的问题。PLQ110 真机验证原版 `ufcsd` 可在停泵通知后完成提交并正常退出。ADSP 供应应答解析仍待排查。[验证范围](docs/progress/battery-78.md)
- PLQ110 真机确认当前附件的真实 ADSP 认证通过判决。按原厂顺序，在认证后先读线材和厂商功率表，再等待 PDO，23G90 真机确认读回。启动前的适配器遥测仍待排查。[验证范围](docs/progress/battery-82.md)
- UFCS 5 V 探测改用当前附件的 PMIC 实测 VBUS。PLQ110 真机读回 4955 mV，三路 BTB 温感、安全退出和普通 DCP 交接通过。高功率执行待完成。[验证范围](docs/progress/battery-83.md)
- 接入 PLQ110 六路 PM8550 Gen3 板级温感，既有 USB 和 BTB 保护采样优先。原厂 IIO 对照、宿主回归和内核构建通过。外壳温度模型与 23G90 设备验收待完成。[验证范围](docs/progress/battery-84.md)
- UFCS 5 V 探测按原厂等待时限观察 PDO 功率就绪，并区分换线后的 BTB 缺样和保护拒绝。PLQ110 换线重测确认 BTB 准入超时和 DCP 回退，PDO 就绪待验。[验证范围](docs/progress/battery-85.md)
- 修复 UFCS 三路 BTB ADC 采样循环越界。PLQ110 真机验证三路 BTB、六路板级温感、UFCS 握手、当前会话认证和首次 PDO 就绪，并确认探测退出后恢复 DCP。[验证范围](docs/progress/battery-86.md)
- 增加独立的 UFCS 5 V／800 mA 首次 PDO 验证配置。PLQ110 确认认证和功率就绪，输入挂起读回未通过，PDO SET 待验。UFCS 退出和 DCP 恢复通过。[验证范围](docs/progress/battery-87.md)
- UFCS 首次 PDO 准入改用独立的 USB 输入挂起属性。PLQ110 在限流写入成功后读到挂起位为 0，安全退出并恢复 DCP。首次 PDO 仍待验收。[验证范围](docs/progress/battery-88.md)
- 修正 PLQ110 首次 UFCS PDO 的挂起读回。真机确认 PMIH010X 挂起、5 V／800 mA 请求应答、独立 VBUS 读回及 DCP 恢复。[验证范围](docs/progress/battery-89.md)

## 开发中 QC 3.0 适配器兼容

- 为 PLQ110 的 HVDCP_3／HVDCP_3P5 适配器接入原厂 5 V／9 V 固定电压接口，保留限流、降压及连接器保护。双编译器宿主回归及完整内核构建通过，QC 升压待真机验收。[验证范围](docs/progress/battery-58.md)

## 开发中 5 V DCP 充电

- 依据同机模块反编译与设备树接入 DCP 类型／subtype、10 W 预算、温区 FCC 和异步 AICL，保留既有 SDP 链路。
- 接入正常协议的过热关断与冷却恢复执行器，修正 Type-C GET／SET 语义和原厂恢复值。双编译器宿主回归与 104 单元内核构建通过。PLQ110 真机确认 2000 mA AICL 限流、CHGR 恒流和正向电池电流。独立硬件 FCC 读回待验。[验证范围](docs/progress/battery-55.md)
- 修复 DWC3 换线时的会话停机顺序。PLQ110 从 Windows 换接原厂充电器再接回时，重新枚举成功，双向各 65,536 字节校验通过。[USB 真机验收](docs/progress/usb-reenum-01.md#r3-真机验收)

## 开发中 Wi-Fi 日志遥测

- 增加 root 只读 loader 日志游标、带序号和时间戳的用户态采集、本地环形缓存，以及局域网断线续传。电脑接收工具支持持久化应答、日志导出和离线缓存导入。
- Clang／GCC ASan／UBSan、端到端宿主回归、iOS 工具交叉编译及 104 单元内核构建通过。PLQ110、23G90 已验证充电器换线期间 Wi-Fi 回传和接收端重启续传，收到 3899 条连续序号记录。启动阶段源日志覆盖 18,162 字节，采集吞吐仍待改进。[验证范围](docs/progress/battery-54.md)

## System03 SDP 充电

- 接入 PLQ110 原厂 PMIC SET 通信、SN28 电池认证、CV 降额记录与 ICL/FCC/FV 投票，支持 SDP 冷启动和拔插恢复充电。
- 接入 PMK8550 ADC5 双路连接器温感与 PM8550VS GPIO6 状态核验。修复后台限流采样错过有效期导致的保护停机，保留温控、认证及新附件代次检查。
- PLQ110、23G90 已验证 500 mA ICL、600 mA 硬件 FCC、CHGR 恒流、IOPS 充电状态和 USB 双向传输。充满、用户暂停、极端温控及其他协议仍待验收。[发布范围](docs/progress/ace6-status.md#system03-电池与-usb-供电) · [最新真机记录](docs/progress/battery-53.md)

## System03 电池与 USB 供电

- 通过 PLQ110 原厂 QUP GENI 硬件 I²C 读取 SN28Z729，发布双电芯与整包电压、SOC、学习满充容量及循环次数。两路 Qmax 均有效时按原厂口径发布整包 Qmax。
- 通过 PMIC 通知及原厂 USB 输入状态及时更新电源来源，分别发布 USB 适配器类型和实际输入功率。只读 CHGR 状态由模式 5 显式启用。
- 恢复电池首页用量数据的 PowerLog 启动链路。历史用量曲线、PowerLog Extended 交接和电池健康详情仍待验收。[实机验证范围](docs/progress/ace6-status.md#system03-电池与-usb-供电)

## System03 环境光与自动亮度

- 接入 PLQ110 前置环境光与接近传感器。光感通过 SSC 和 HID 送入 CoreBrightness，接近事件可触发熄屏和恢复。
- AA605 使用原厂 Apollo 亮度映射。内置光感首次就绪时，CoreBrightness 继承当前显示亮度因子，并将原生默认下降时长参数由 60 秒校准为 16 秒。PLQ110 真机记录中，一次无挡变暗的实际渐变为 6.90 秒，变亮为 2.50 秒。[验收范围与构建记录](docs/progress/environment-14.md)

## System03 手电筒

- 接入 PM8550 双通道手电筒与 23G90 控制中心，按原厂最高档设置 200 mA 总电流上限，取消固定 30 秒关灯时限。PLQ110 真机通过调档、持续照明、手动关灯和五指返回验收。 [验证记录](docs/progress/torch-01.md)

## System03 PMIH010X 触感反馈

- 接入 PLQ110 的 PMIH010X 驱动与 HakiosAudio Actuator 路由。Stage1 从 V53 identity 发布声学 ID，System03 的系统触感可以送到马达。用户在 R4 真机载荷上确认了实际震感和手动触发反馈。[真机验证范围](docs/progress/haptics-01.md#r4-真机结果)

## System03 DPU 10 位前景合成

- DPU 双混合器可直接读取符合条件的 RGB10 前景，省去转为 BGRA8888 的逐像素处理。通过 `fb_dpu_rgb10=1` 显式启用，真机验收待完成。 [实现与宿主验证](docs/progress/dpu-composition-01.md)

## System03 显示刷新时序

- 在 PLQ110 的 INTF1 120 Hz 命令模式下，通过硬件 TE 计时校准刷新周期。IOMFB 发布实测周期，backboardd 使用对应的小数 heartbeat，VSync 通知按可用的 TE 相位调度。 [真机验收](docs/progress/ace6-status.md#system03-显示刷新时序验收)

## System03 面板亮度控制

- 通过 AA605 面板的 DCS 接口调节亮度。最低档使用原厂实测的 DBV 8，最高常规档为 3515，侧键熄屏写入 0。旧版保存的最低亮度会映射到新范围。 [验证记录](docs/progress/ace6-status.md#system03-面板亮度控制)

## System03 视频编解码与 Safari 合成

- 接入 SM8750 Iris v3.5 的 H.264、HEVC 硬解及 H.264 硬编。带 Wi-Fi 的 UFS 配置默认打包本机 VPU 固件和 VideoToolbox 插件。
- 单遍合成视频与半透明播放控件，减少面板内存读回。修正应用切换动画中裁剪行的非对齐写入。
- 修复 Safari 播放期间仅更新界面时丢失视频层导致的间歇黑闪。显示驱动按提交中的更新和清除标志合成图层。[真机与宿主验证](docs/progress/ace6-status.md#system03-视频编解码与-safari-合成)

## System03 Wi-Fi 重连

- 修复大流量传输后 Wi-Fi 停止收包、重新连接时收不到握手帧的问题。发送线程为接收和控制通道预留缓冲，驱动会补回分配失败的接收缓冲。
- 修复站点编号为 0 时重连后无法获取 IPv4 的问题。驱动确认连接丢失后会清理旧连接并通知系统。[真机对照与验证范围](docs/progress/ace6-status.md#system03-wi-fi-重连验证)

## System03 Wi-Fi 下行

- 修正 160 MHz 信道识别和双流接收能力声明，默认启用 Block Ack。Ace 6 真机三轮局域网 HTTP 下载达到 117.22–153.64 Mbps。[测试记录](docs/progress/ace6-status.md#system03-wi-fi-下行验证)

## System03 内置扬声器

- 接入 K90 的 AudioReach 异步播放链路，使用 Ace 6 的 LPASS 固件、DMA 和双 TFA9866 功放。
- 真机通过低音量播放与 PCM 排空验收。ADSP PAS 关停仍待解决。[验收记录](docs/progress/ace6-status.md#system03-扬声器播放验收)

## System03 公共平台层

- 统一 WLAN 与 ADSP 诊断的 AOSS QMP 确认和共享通道生命周期。
- 复核 RPMh CMD_DB、TCS 命令确认和 BCM 聚合状态，统一 GPU 和 PAS 诊断的 SCM 标准调用。
- 完成 Wi-Fi 开关两种内核构建及 System03 真机综合验证。ADSP PAS 关停超时仍待解决，历次试验已归档。[验收记录](docs/progress/ace6-status.md) · [ADSP 调查](docs/progress/adsp-pas-shutdown.md)

## 源码仓库重组

- 主仓库固定内核、用户态和 TrollStore 三个子模块。各组件从官方上游建立 Ace 6 分支。
- 板级、Direct Metal、AIR 和 TrollStore 的既有适配归入组件源码。Mesa、XNU、FreeBSD LinuxKPI 和 Linux ath12k 的外部构建补丁继续随各自构建入口维护。
- 延续第 33 轮的 GPU 缓冲区完成状态修复、零拷贝和异步提交。历史故障分析与真机验证见[进度记录](docs/progress/ace6-status.md)，本次宿主验证见[源码迁移](docs/progress/source-migration.md)。
