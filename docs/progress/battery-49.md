# battery-49 · ADC5 mailbox 握手与槽位状态

## 原厂对照与修复

- 同机 `qcom-spmi-adc5-gen3.ko` 在 `adc5_gen3_poll_wait_hs` 中最多读取握手寄存器 150 次。`HS=1` 时还要核对 `CONV_REQ=0`。两次检查之间按 100–110 µs 请求睡眠。原厂 SPMI 跟踪中，左路结果读回后依次向 `EOC_CLR`、`PERPH_CH` 和 `CONV_REQ` 写入 `1`、`0` 和 `1`，随后曾读到 `HS=1, CONV_REQ=1`，再读到 `HS=1, CONV_REQ=0` 才配置右路。旧驱动用 15 ms 墙钟截止代替 150 次实际读取，线程较晚唤醒时会直接退出。现在按原厂读次数计数，保留 100 µs 睡眠和硬件握手检查。[OnePlus ADC5 驱动](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c#L485-L520)
- 旧驱动用同一个 `pending` 表示转换未决和结果清除未决。迟到的清除被消费后，下一次读取见到空闲 mailbox 且 slot 0 状态位已清，仍会额外禁用槽位。现在分别跟踪两种事务。清除请求被消费且 slot 0 标志位清空后即可配置新转换。没有完成凭据的转换仍经槽位禁用或迟到状态清理后才能复用。每路样本须有新 EOC 和已确认的清除应答，双路合格后才更新温控。

## 验证与剩余证据

- 宿主分别复现了线程以 150 µs 间距唤醒、旧截止点漏读清除应答，以及清除超时后错误发送禁用命令。Clang 和 GCC ASan／UBSan 全部通过，覆盖 150 次上限、迟到清除、迟到转换、相邻槽位隔离、温控和 SDP 保护。23G90 内核编译并链接 104／104 个单元。
- 对照 `battery-44`、`battery-45` 和 `battery-47` 的原始日志，三次都在超时返回后读到 `HS=1, REQUEST=0, STATUS1=0, EOC=0, ERRORS=0`。`battery-44` 当时未启用 ADC IRQ。`battery-45` 和 `battery-47` 的累计 IRQ 数分别为 17 和 966，无法还原失败请求的 IRQ 增量。宿主可由 EOC 未出现或清除应答迟到两条路径得到这组状态。现场首次超时的阶段仍待确认。后续验收以失败时的 `stage`、`slot_state` 和本次 IRQ 增量确认故障位置，并同时验证两路温感、拔插和 SDP 恒流。本轮未上机。[battery-48 的阶段区分](battery-48.md) · [battery-47 真机记录](battery-47.md)
