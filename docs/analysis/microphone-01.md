# microphone-01 · PLQ110 内置麦克风

PLQ110 System03（23G90）上的 R18 日常包完成了冷启动后首次采集和五次重新采集。六次均交付非零 PCM，首批采样到达后 HAL 短读为零。用户已确认 R16 诊断包的两次应用录音回放正常。R18 回放听感待确认，语音备忘录提前停止问题暂缓排查。

## 原厂采集路径

从 PLQ110 的 Android 读取 `/odm/etc/mixer_paths.xml` 和 `/odm/etc/resourcemanager.xml`。`handset-mic` 使用 48 kHz、双通道、24 位硬件格式，对应 ALSA 设备 `00-32` 的 `CODEC_DMA-LPAIF_RXTX-TX-3`。通用 `sku_sun` 的同名预设使用数字麦克风。PLQ110 的录音适配采用 `/odm` 的机型配置。

| 模拟输入 | WCD939x SoundWire 通道 | LPASS TX 路由 |
| --- | --- | --- |
| AMIC1 → ADC1，ADC_HIFI | SWRM_TX2_CH1 | SWR_MIC4 → DEC1 → TX_AIF1_CAP |
| AMIC5 → ADC4，ADC_HIFI | SWRM_TX3_CH2 | SWR_MIC9 → DEC0 → TX_AIF1_CAP |

运行态 sysfs 确认 TX 侧 WCD939x 从设备 `0e:01170223` 由 `swr2` 枚举。设备树的 VA SoundWire master 位于 `0x07630000`，TX macro 位于 `0x06ae0000`，WCD939x 复位使用 TLMM GPIO101。OnePlus 驱动在打开 ADC 路径时先配置 SoundWire 时钟，再使能数据通道，并在退出时断开端口。接入前需要落实板级供电、复位、麦克风偏置、端口和寄存器恢复的顺序。

`/odm` 的 `ADCx ChMap` 会覆盖设备树从端映射里的默认主端通道。按 OnePlus 的通道类型表和真机 `qcom,swr-port-mapping` 解码，ADC1 使用 codec port 0 / mask `0x01`，连接 master port 3 / mask `0x01`。ADC4 使用 codec port 1 / mask `0x02`，连接 master port 4 / mask `0x02`。

从真机的 regulator sysfs 核对，`ldob15` 为 1.8 V，`bobb1` 为 3.296 V，`ldoi2` 为 1.2 V。录音复用扬声器初始化已取得的 `ldob15` 请求。`ldoi2` 也供给 UFS PHY 的参考时钟，保留至本次系统运行结束。录音停止时撤销 `bobb1` 请求，并恢复本次占用的 LPASS 时钟、SoundWire 和 codec 状态。设备树将 WCD939x 的 MIC BIAS1 和 MIC BIAS4 都设为 2.7 V。

## AudioReach 接入

K90 的采集图和异步 READ_BUF 生命周期可作为 SM8750 的参考。Ace 6 已有可工作的 GLINK/GPR 以及 AudioReach 播放路径。第一阶段将播放与录音完成通知按 GPR 目标端口分发，注销回调时等待正在执行的回调结束。传输等待区按请求识别 PRM 的资源申请和释放应答，并核对 DSP 返回状态。宿主 ASan/UBSan 覆盖请求和释放的成功、错误、截断及误配应答。带 Wi-Fi 的完整内核构建通过 86/86。

采集图已接入同一 LPASS/GPR 实例，使用 RXTX TX_3 的双通道 24 位硬件输入，经 MFC、PCM 模块和读共享内存转换为 48 kHz PCM16。采集保留独立的 DMA 槽，收到对应令牌的完成回包并核对地址、状态和长度后，按提交顺序交付音频。图关闭未确认时保留 DMA 映射，等待既有 ADSP 退出流程。

PLQ110 原厂 `swr_ctrl_dlkm` 使用 SoundWire 2.0 寄存器布局。VA 主端使用 EE1，在切换帧 bank 时核对广播应答以及主从两端的活动 bank。两条 ADC HiFi 数据路径使用 9.6 MHz SoundWire 通道时钟。LPASS 的 48 kHz PCM 采样率由 TX decimator 单独设置。

现有 HakiosAudio HAL 通过 `/dev/hakios-mic` 非阻塞读 48 kHz 单声道 PCM16。驱动按打开和关闭设备管理采集会话，从双通道 PCM 选取 DEC1 的 AMIC1。开始、停止和 DSP 控制由 ADSP 工作线程处理。板级错误或无应答时终止本次采集，并保留释放尚未确认的资源。

候选复用 PLQ110 System03、Boot、Stage1 和 HAL，通过 `ace6_mic=1` 显式开启录音，设置 `loader_return_after=0`。录音验收仍需确认音频可辨识、连续多次启停可靠，以及扬声器和触感共存。

## 真机结果

首个候选在 PLQ110 System03（23G90）启动，USB 双向各校验 64 KiB。HAL 成功打开录音设备，PRM 确认两项核心和两项时钟请求。WCD939x 进入端口配置，首个停止点为主端 HCTRL（端口 4、bank 1、偏移 `0x1474`）。上游 HakiOS 已记录同类 TX HCTRL 始终读回零，OnePlus 保留全行默认设置的写入。这里将 HCTRL 当作可镜像回读的寄存器，导致采集提前停止。此次 HAL 请求 6.37 秒采样，内核交付零帧，四项 PRM 释放均获应答。

返回 Android 后，从原厂 `/proc/va_swr_ctrl/swr_mstr_ctrl_regdump` 读到 VA 主端版本 `0x02010000`，端口 3 和 4 的两组 HCTRL 都读回 `0x00`。修订版保留 HCTRL 的全行写入，核对可回读的端口配置、广播应答和主从活动 bank。同时用真机应答确认 PRM 返回的参数 ID。SoundWire 宿主回归覆盖 HCTRL 无读回镜像时的双 bank 启停和广播超时。

R2 在同一会话中复现录音无声。HAL 打开 `/dev/hakios-mic`，四项 PRM 请求成功，VA SoundWire 主端启动失败，随后收到四项释放应答。HAL 请求 8.28 秒采样并收到零帧。本次失败发生在建立 AudioReach 采集图之前。语音备忘录立即结束录音的具体错误仍待捕获。

R3 按 OnePlus 的 `swrm_runtime_resume()` 和 `swrm_clk_pause()` 补上每次获取时的主端复位和停钟。原路径只逐项写配置并复位 codec，缺少原厂清理主端 bank、FIFO 和枚举状态的步骤。真机连续两次通过 WCD939x 枚举、ADC 路由和 AudioReach 建图及启停。首批提交 4 个 DMA 请求，驱动记录应答错误，消费 0 个完成。两次 HAL 分别请求 6.27 秒和 0.09 秒，均收到零帧。 [OnePlus SoundWire 主端驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/soc/swr-mstr-ctrl.c)

R4 按 AudioReach Engine 和 GraphServices 的 `rd_sh_mem_ep_api.h` 解析 56 字节的 `READ_BUF_DONE_V2`。Linux 头文件中多出的 `offset` 使原实现要求 60 字节，并将原始应答的时间戳误读为缓冲区偏移。回归使用独立构造的 14 字原始应答，覆盖非零时间戳、地址与令牌匹配、PCM 边界，以及数据与元数据错误。 [AudioReach 应答定义](https://github.com/AudioReach/audioreach-graphservices/blob/4c8d9cdb7cd7654e5fdab447eed648526787304b/spf/api/modules/rd_sh_mem_ep_api.h#L349) · [Linux 应答定义](https://github.com/torvalds/linux/blob/v7.0/sound/soc/qcom/qdsp6/audioreach.h#L325)

R4 在 PLQ110 System03（23G90）首次从 DSP 向 HAL 交付数据。HAL 请求 5.12 秒，收到 4.67 秒，约 90 ms 后开始收到采样，单声道峰值为 0，共记录 218 次短读。采集图关闭和四项 PRM 释放均获应答。该记录覆盖 HAL 读取的 DEC1，尚缺 DEC0 的样本幅度和语音备忘录提前停止时的应用错误。

Android 原厂录音期间，WCD939x 的 `ANA_TXSCBIAS_CLK_EN` 由 0 变为 1，四路 `IBIAS_LDO_DRIVER` 均设为 1，然后为 MICBIAS1 和 MICBIAS4 供偏置。R5 补齐这些寄存器写入、偏置稳定时间与关停恢复。TX DEC0/1 也按原厂启用时的状态设置 `TX_PATH_SEC0` bit 2，在 `TX_PATH_SEC2` 建立 HPF 门，等待硬件规定的 6 ms 后应用增益。保留 TX 路由、DSP 声道选择和采集格式。候选增加显式开启的双声道幅度统计，日志只留帧数、峰值和非零样本计数。PRM、DMA 和 SoundWire 宿主回归通过，带 Wi-Fi 全内核编译和链接通过 88/88。 [OnePlus LPASS TX macro](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/asoc/codecs/lpass-cdc/lpass-cdc-tx-macro.c)

[OnePlus PLQ110 音频设备树](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-devicetree/oplus/ktm-24851-audio-sun-overlay.dtsi) · [OnePlus WCD939x](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/asoc/codecs/wcd939x/wcd939x.c) · [Linux Q6PRM](https://github.com/torvalds/linux/blob/v7.0/sound/soc/qcom/qdsp6/q6prm.c) · [K90 AudioReach 采集](https://github.com/iola1999/hackios-xnu-kernel/commit/1b4dba374fb8c9763aede307fca2dfa650814947)


R5b 在同一系统上通过 USB 双向校验，录音会话成功配置 WCD939x 并切换 SoundWire bank。DEC0 拒绝写入 `TX_PATH_SEC0` bit 2，采集在建立 DSP 图前终止，四项 PRM 释放均获应答。OnePlus 的 TX 启动序列不写该字段，R6 撤销这项试探写入，保留偏置和 HPF 配置。R5 的首次打包超过加载器组装后的 cmdline 上限，R5b 起以 `ace6_mic=2` 选择本地采样统计，长度与 R4 一致。

R6 通过 PLQ110 System03 成功建图并收到 332,160 帧。DSP 两个 PCM 声道的峰值和非零样本计数均为 0，静音出现在 HAL 选取主麦克风声道之前。HAL 请求 6.99 秒，实际读取 6.40 秒，统计 299 次短读。采集图关闭与四项 PRM 释放均获应答。

从原厂 Android 的 /vendor_dlkm 读取实际加载的 WCD939x、SoundWire、LPASS TX/VA、公共 LPASS 和 machine 模块，通过 ELF 符号及局部反汇编核对采集路径。原厂真机设备树确认 VA FS 发生器序列与现有实现一致。R7 本地诊断在首个 DMA 读缓冲区加入标记，并在收到应答后核对覆盖状态及 LPASS/SoundWire 实时寄存器，区分 DSP 实际写入静音与共享缓冲区未被写入。

R7 在 PLQ110 System03（23G90）通过 USB 双向校验。DSP 覆盖了首个 3,840 字节 DMA 缓冲区中的诊断标记，双声道共收到 639,360 帧，每个声道的峰值和非零样本计数均为 0。TX DEC0/1 的启用状态、MUX、采样率，以及 VA SoundWire 活动 bank 的端口号、采样间隔和数据线均与原厂活动状态一致。HAL 请求 13.38 秒，读取 12.33 秒，首批约 90 ms，记录 577 次短读。采集图关闭和四项 PRM 释放均获应答。此次未捕获语音备忘录提前停止时的应用错误。

在同一台 PLQ110 上，原厂 Android 的 AAudio 输入两次各交付 144,000 帧，两个声道均有非零采样。取证只保存采样计数、峰值和设备控制事务。原厂录音在端口配置前向非活动 bank 的 `0xf0` 写入主机时钟分频，使用设备号 15 和普通命令 ID，切换 bank 时才使用特殊命令 ID 15。原厂切换期间同样出现 `0x80000`，待硬件稳定后确认中断。实际从端类别为 `0x0e`，正常启停期间未向其下发 paging 从端使用的 Base Clock 或 Bus Clock Scale 命令。 [OnePlus SoundWire 主端](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/soc/swr-mstr-ctrl.c)

R8 补齐从端时钟分频和数据端口控制，保留硬件错误、端口读回及 bank 应答检查。按当前 codec 版本恢复 WCD939x 模拟基准和滤波初始化，按原厂顺序设置采集路径并在 DSP 图启动后解除 TX decimator 静音。宿主通过 SoundWire、PRM 和 DMA 三项 ASan/UBSan 回归。带 Wi-Fi 的内核通过 88/88 编译和链接。录音恢复和语音备忘录启停仍待该候选的应用级验收。

R8 在 PLQ110 System03（23G90）上通过 USB 双向各 65,536 字节校验。两次采集分别收到 263,040 和 128,640 帧，DSP 写入两个 PCM 声道的样本全为零。HAL 分别收到 5.07 和 2.47 秒数据，统计 237 和 115 次短读。两次均完成采集图关闭和四项 PRM 释放，测试后已返回 Android。用户实测语音备忘录仍提前停止，当前日志尚无应用层错误码。

R9 对照原厂运行时事务，补齐四个 LPI SoundWire 引脚的活动配置和输出锁存状态，先配置引脚再启用 VA 时钟。TX 路由在 DSP 建图前准备，TX 时钟、麦克风偏置、decimator 和 SoundWire 数据端口在 DSP 图启动后依次启用。关停时先还原 decimator，再还原其时钟。采集端点按原厂顺序分别应用 48 kHz、24 位、双声道媒体格式与 RXTX TX_3 接口配置。两项参数中的有效长度均为 12 字节，包内另有 4 字节对齐填充。原厂跟踪同时出现了静音检测配置，用于上报事件，本轮未把它作为信号路径的必需配置。 [Linux LPASS LPI 寄存器](https://github.com/torvalds/linux/blob/v7.0/drivers/pinctrl/qcom/pinctrl-lpass-lpi.h#L18) · [AudioReach 硬件端点协议](https://github.com/AudioReach/audioreach-graphservices/blob/4c8d9cdb7cd7654e5fdab447eed648526787304b/spf/api/modules/hw_intf_cmn_api.h)

R9 通过 PRM、采集 DMA 和 SoundWire 三项 ASan/UBSan 宿主回归。带 Wi-Fi 内核通过 88/88 编译及链接。PLQ110 System03（23G90）通过 USB 双向各 65,536 字节校验。两次采集的 412,944 和 56,784 帧仍为双声道全零，两次关闭均获得图关闭及四项 PRM 释放确认。用户确认语音备忘录仍提前停止。第二次关闭附近 audiomxd 记录语音备忘录的 `background audio processAllowed = 0`，缺少应用错误或中断原因，尚无法判断因果关系。

## 原厂 DSP 图和资源事务

在同一台 PLQ110 上，Android AAudio 持续 3 秒取得 144,000 帧，两个声道均有非零采样。跟踪原厂 GPR 事务取得 1,672 字节开图载荷、1,256 字节启动前配置和 176 字节启动后配置。CODEC_DMA 源模块位于 ADSP 的设备子图，方向为采集，性能模式为 2，场景为通用值 `0xffffffff`，容器使用 LPI heap 2。启流前先设端点帧大小因子 1 和电源模式 2，随后将端点配置为 48 kHz、24 位、双声道和 RXTX TX_3。启动后配置发给流侧模块。R10 同步设备端点的已知配置，保留现有 PCM 流侧模块。

原厂 PRM 最先向实例 2 发送参数 `0x08001a6e` 和 4 字节值 1，然后才申请 `0x08001032` 资源 2 和 TX 时钟。实际加载的 `audio_prm_dlkm.ko` 中，`audio_prm_set_vote_against_sleep()` 根据设备配置选择该参数，释放沿用同一参数和值。R9 对这两个资源都使用了 `0x08001032`。R10 改为每项资源显式指定请求参数，保留应答匹配及逆序释放。原厂切换至 TX 或切回 VA 时交接两路时钟请求。Ace 6 录音同时直接控制 VA 主端和 TX macro，当前保留本次会话持有的两路时钟。

R10 已通过 PRM、采集 DMA 和 SoundWire 三项 ASan/UBSan 回归，带 Wi-Fi 内核编译及链接通过 88/88。System03 摘要与已验证基底一致，包内合成差异限定在内核和启动参数。撤除用于验证 DMA 写入的标记和寄存器快照，保留显式开启的双声道幅度统计。

R10 在 PLQ110 System03（23G90）上通过 USB 双向各 65,536 字节校验。DSP 明确应答新的防休眠申请与释放，端点配置、图启停和其余资源释放均成功。一次采集交付 209,424 个双声道帧，每声道非零样本数均为 0。HAL 请求 4.46 秒，实际读到 4.03 秒，共记录 188 次短读。用户反馈症状依旧。已捕获的日志没有给出语音备忘录自动退出的错误码。

R11 检查了原厂录音事务中两条 SoundWire 数据口的主从寄存器写入，端口、通道位掩码、采样间隔和数据线与现有驱动配置一致。原厂流侧采用 Q23、32 位容器及 30 字节有效的 PCM 格式参数。修正采集流容器的图位置和格式参数长度。显式选择 24 位对照时，让 CODEC_DMA 直接连到 PCM encoder 和共享内存，按 Q23 统计两个声道的原始样本，再转换到 HAL 使用的 PCM16。该模式用于确认静音是否在 MFC 和 PCM converter 之前出现。Q23 符号扩展、DMA 帧边界、PRM 和 SoundWire 回归均通过，完整内核构建通过 88/88。

R11 在 PLQ110 System03（23G90）上通过 USB 双向各 65,536 字节校验。24 位对照路径连续交付 593,424 帧，双声道峰值和非零样本数均为 0。原图的 MFC、PCM converter 以及将 24 位降为 16 位的步骤因此可以排除为全零的来源。HAL 请求 12.44 秒并读到 11.43 秒，记录 535 次短读。采集正常关闭并获得四项 PRM 释放应答。语音备忘录提前停止的应用错误仍待获得。

R12 进一步对照 OnePlus 时钟管理器和原厂 PRM 载荷。音频录制与 VA SoundWire 同时使用时，原厂在 TX 核心时钟 `0x30c` 上合并引用，切回独立 VA 路径时才投票 `0x307`。R12 改为在录音会话期间仅持有共享 TX 时钟，完成板级寄存器恢复后释放。在显式诊断模式下，停止录音时同时报告环形缓冲区收到、溢出丢弃和未读帧数，以及预填充和短读次数。保留 R11 的流容器图位置与格式长度修正，24 位对照源码已归档到本地，候选恢复 PCM16 输出。 [OnePlus LPASS 资源时钟管理器](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/asoc/codecs/lpass-cdc/lpass-cdc-clk-rsc.c)

R12 通过 PRM、采集 DMA 和 SoundWire 三项 ASan/UBSan 宿主回归，完整内核编译及链接通过 88/88。与 R10 复用相同的 System03、Boot、Stage1、辅助卷、HAL 和身份载荷，实际 cmdline 与 R10 一致。

R12 在 PLQ110 System03（23G90）上通过 USB 双向各 65,536 字节校验。仅申请原厂共享 TX 时钟时，采集图正常启停，三项 PRM 请求及释放均获应答。DSP 交付 264,144 帧，两个声道仍为全零。环形缓冲区至少有六次启动阶段空读，溢出丢弃 17,552 帧，结束时余 2,880 帧，共交付 243,712 帧，与 HAL 实际收到的 5.07 秒吻合。环形缓冲区进入读分支后没有供不应求，HAL 却有 237 次短读。驱动此前把每次读取硬限制在 1,024 帧，空闲容量无法弥补每个回调的截断。

R13 去掉临时栈缓冲带来的每次 1,024 帧上限，使用受读取互斥锁保护的缓冲区完整读取本次请求范围内已就绪的帧。写方旋锁仍在拷入用户缓冲区前释放。直接测试读取函数，覆盖 1,136 帧跨环边界读取、部分拷贝失败、欠载后重新预填充和整环读取。PRM、采集 DMA 和 SoundWire 宿主回归及带 Wi-Fi 的完整内核构建均通过。候选已打包，实机验收需要核对实际最大读取请求、溢出和 HAL 短读次数。DSP 全零与语音备忘录提前结束仍在排查。

## 真机驱动反汇编和 LPASS 初始化

从 PLQ110 原厂 Android 查询已加载模块及其文件摘要。反汇编 WCD939x、SoundWire 主端、LPASS 公共组件和 VA/TX macro，确认 WCD939x 使用两次 80 µs 的复位等待及 10 ms 模拟基准预充。VA 和 TX 的时钟启用路径调用 `regcache_sync_region()`。此前的 `regmap_reg_write` 跟踪没有覆盖缓存同步直接写到寄存器的部分。

用 `__lpass_cdc_reg_write()` 跟踪原厂 AAudio 双声道采集，同时读取电平，收到 144,000 帧，峰值为 257 和 291。原厂在 VA FS 时钟配置后、启用 SoundWire 总线时钟前，写入 VA `0x00d0/0x00d4/0x00d8`，值均为 `0xcc`。此外，建图启动后、开启 TX MCLK 和帧计数前，TX 回写 DEC0 `SEC7`（`0x042c`）为 `0x0a`。这两组来自原厂 VA/TX 初始化的写入在 Ace 6 录音路径中缺失。本轮补齐 VA 的 `0xee` 掩码和 TX 的 `0x3f` 掩码，沿用采集会话寄存器的检查与逆序恢复。Android 缓存同步也写入了自身 VA decimator 路由，Ace 6 的本次录音通过 TX DEC0/1。 [OnePlus VA macro](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/asoc/codecs/lpass-cdc/lpass-cdc-va-macro.c) · [OnePlus TX macro](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/audio-kernel/asoc/codecs/lpass-cdc/lpass-cdc-tx-macro.c)

R14 保留 R13 环形缓冲区读取改动。显式诊断模式额外记录两组 LPASS 寄存器改写前的值，以及录音开始时的 WCD939x 偏置、时钟、复位和数据模式与 SoundWire 链路状态。PRM、采集 DMA、SoundWire 和环形缓冲读取四项 ASan/UBSan 回归通过。含 Wi-Fi 的完整内核构建通过 88/88，载荷复用现有 System03 和已验证的启动资源。上述初始化差异是否造成静音，仍需通过 HakiOS 的 DSP 双声道电平和应用录制结果确定。

R14 通过 PLQ110 System03（23G90）启动及 USB 双向各 65,536 字节校验。宿主另用模拟寄存器运行实际 VA/TX 初始化函数，验证写入顺序、掩码保留和被拒绝写入时的失败路径。用户确认语音备忘录仍在点录音后立即停止，随后通过五指手势返回原厂 Android。USB 日志未捕获此次操作对应的 HAL 打开设备、采集图或 PCM，尚待确认会话在哪一层失败及 R14 的输入电平。

返回 Android 后，只读核对同一 Data 卷的 APFS 检查点。分配器尚有 1,813,232 个空闲 4 KiB 块，约 6.9 GiB。R14 辅助卷对应的 HakiosAudio 二进制摘要一致，含四声道 Codec 的 MaxInputChannelCount 和四个数据源。 [K90 输入路由问题](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/6df923abf29ebeaeb20c72d51a78b56e6a418cf5/docs/analysis/2026-12-08-rca-m20-play-and-record-route.md)

应用取证包复用 R14 内核、HAL、System03 和实际启动参数，只在 RAM 辅助卷增加 PCM 计数探针和实时音频日志。两次 RAM 启动都完成双向 65,536 字节 USB 校验，随后在探针产出前回到 Android。第二次最后取得 launchd 的早期初始化日志，共收到 8 份通过 CRC 的快照。Android 两次均已完成启动，pstore 均为空。本次取证没有获得事故原因、应用错误码或麦克风电平。

## TX 启停和 WCD939x 输入选择

R15 沿用原厂 TX decimator 的启停顺序。启动时先静音，打开时钟。在模拟输入稳定期间，驱动按需切至 150 Hz 高通滤波，切换 SEC2 门控并等待 6 ms，再锁存 0 dB 增益。服务线程在 10 ms 后解除数字静音，约 300 ms 后恢复原滤波档位。录音提前结束时，驱动先取消待执行的操作，再关闭时钟并复位 decimator。

R16 核对了 WCD939x 两个寄存器内的四个选择字段。复位值 `0x3127=0x11` 和 `0x3128=0x23` 同时选中了 ADC2、ADC3。驱动用 `0x3f` 掩码写入 `0x01` 和 `0x20`，保留 CH1 的 AMIC1 和 CH4 的 AMIC5，关闭 CH2、CH3。关停时恢复原寄存器值。R14 至 R16 的组合首次在 HakiOS 取得两个声道的有效 PCM。现有真机数据只覆盖这组修改的综合效果。

## System03 录音回放验证

PLQ110（23G90）使用本地 R16 诊断包，启动后先做两次短时直接读取，随后由用户在应用中录音。HAL 读取 DEC1 的单声道 PCM16。两次应用录音均有有效信号，用户确认回放正常。

| 会话 | DSP 双声道帧 | 两声道峰值 | 主麦交付帧 | 溢出丢弃帧 | 关闭时未读帧 | 欠载次数 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 自检 1 | 177,744 | 99 / 132 | 173,808 | 688 | 3,248 | 0 |
| 自检 2 | 76,944 | 13 / 16 | 72,704 | 816 | 3,424 | 0 |
| 应用 1 | 195,024 | 119 / 617 | 194,304 | 0 | 720 | 0 |
| 应用 2 | 152,784 | 93 / 292 | 151,248 | 0 | 1,536 | 0 |

自检程序在打开设备后等待 190 ms 才开始读取。应用两次请求 4.16 秒和 3.28 秒，收到 4.04 秒和 3.15 秒的 PCM，首样本延迟分别为 110 ms 和 130 ms。最大单次请求均为 1,104 帧，HAL 记录短读均为零。四次录音的设备和流子图均收到 STOP、CLOSE 成功应答，12 次 PRM 释放全部成功。USB 双向各校验 65,536 字节，273 份快照通过 CRC，另有 6 次读取失败。退出时收到 MEM_UNMAP 应答，设备已返回 Android。

## 日常录音与预填充

R17 把 WCD939x 操作移到 `annibale_audio_mic_wcd.inc`，移除启动自检及临时寄存器快照。AudioReach 就绪时默认注册 `/dev/hakios-mic`，打开设备后才启动采集。`ace6_mic=1` 为日常模式，`0` 关闭输入，`2` 开启会话统计。R17 完成含 Wi-Fi 的内核编译链接及宿主模拟。

宿主在 48 kHz 下以 960 帧为一个 DSP 周期，从首个采样起算 40 ms 开始读取。原先固定预填充 1,920 帧，每次读取 1,104 帧时第七次只剩 1,056 帧，每次读取 1,136 帧时第六次只剩 1,040 帧。首次读取延后至 100 ms 时，DSP 已交付 4,800 帧，原环形缓冲区只能容纳 4,096 帧。

R18 首次读取及欠载后按请求量重新预填充，目标为较大者（本次请求或 960 帧）再加 960 帧。HAL 最多分块读取 4,096 帧。环形缓冲区按两倍最大预填充量配置为 10,112 帧，容纳越过门槛的整块 DSP 数据和下一次 HAL 回调前的输入。持续读取时直接交付可用帧，发生欠载时保留短读计数。

仓库的 `devices/ace6/test-audio-capture.c` 覆盖九种固定读取长度的起始相位。宿主另以模拟锁、UIO 和 DSP 调用实际驱动函数，90 组等速时序均无溢出和欠载。ASan/UBSan 回归覆盖跨环、部分拷贝失败、真实欠载和重新预填充、溢出、关闭重开、旧会话隔离和关停失败时的资源所有权。PRM、DMA、SoundWire、WCD939x 和 VA/TX 回归通过。含 Wi-Fi 内核编译链接通过 88/88。

## R18 日常包真机验证

PLQ110 通过 RAM 启动 System03（23G90），使用 `ace6_mic=1` 按需采集。USB 双向各校验 65,536 字节。首次录音直接由应用启动，随后关闭并重新打开输入设备五次。

| 采集顺序 | HAL 请求（秒） | 内核交付（秒） | 首样本延迟（毫秒） | PCM16 峰值（满幅 32,768） | 首样本后短读次数 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 3.22 | 3.10 | 110 | 265 | 0 |
| 2 | 3.35 | 3.24 | 110 | 153 | 0 |
| 3 | 2.13 | 2.00 | 130 | 14 | 0 |
| 4 | 3.40 | 3.28 | 110 | 295 | 0 |
| 5 | 3.35 | 3.24 | 110 | 190 | 0 |
| 6 | 2.80 | 2.66 | 130 | 368 | 0 |

HAL 按 48 kHz 帧数分别计算各项时间，显示精度为 10 毫秒。第 3 次峰值较低，需结合当时的声源和回放听感判断。环形缓冲区的溢出和欠载计数仅在统计模式下提供。

六次采集的设备和流子图均收到 STOP、CLOSE 成功应答。每次依次释放共享 TX 时钟、数字编解码器核心和 LPASS 唤醒请求，18 次释放均核对了应答类型、参数和状态。退出时播放子图关闭，收到 `MEM_UNMAP` 成功应答，设备返回 Android。

USB 读取中有 178 份快照通过 CRC，5 次读取失败。宿主保留了 12 份含采集事件的快照。旧脚本按整行文本去重，将六条首样本延迟合并成两条。对重叠快照按 `CLOSE CAPTURE CODEC` 令牌重新关联后，九条 HAL 停止记录对应六次独立采集。

第 4 次采集的 64 KiB 日志尾部从录音中途开始，保留了 3.28 秒 PCM 交付、关图和资源释放记录。其余五次采集还可直接核对启动阶段的 PRM 申请和 START 应答。驱动在建图和板级输入启动成功后才开始提交 DMA 读取。
