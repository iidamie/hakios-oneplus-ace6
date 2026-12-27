# battery-48 · ADC5 完成等待与应答超时

## 原厂对照

同机 `qcom-spmi-adc5-gen3.ko` 的 `adc5_gen3_do_conversion` 在提交请求前重置 completion。原厂 ISR 读取 SDAM 的 `EOC_STS`、`STATUS1` 和 `CONV_ERROR_STS`，以 `STATUS1.EOC`、slot 0 EOC 和无转换错误判断是否通知。每次等待超时后，线程再查 slot 0 的锁存 EOC，最后一次也查。模块最多等待十次，每次 13 jiffies。该机原厂 `CONFIG_HZ=250`，对应每次 52 ms、名义总预算 520 ms。原厂 SPMI 仲裁器先清对应 APID 的 IRQ，再清 PMIC 外设的锁存位。[原厂 ADC5 等待与 ISR](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c#L552-L573) · [原厂 SPMI 确认](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/spmi/spmi-pmic-arb.c)

## 已复现问题与修复

- 旧循环从最后一次睡眠返回后先判断是否超时，直接漏掉截止点的 EOC。宿主用例让 EOC 恰好在旧截止点 500 ms 置位，修复前返回超时。修复后每次唤醒先读取 slot 状态，再决定是否退出。按原厂 52 ms 周期等待，最多十个周期。无 IRQ 或已屏蔽时沿用 1 ms 的 slot 轮询。
- IRQ 处理仍只确认本驱动的 SDAM 外设。每次等待在读取 slot 前记录 IRQ 序号，挂入等待后再次检查，覆盖读状态和挂入之间到达的 IRQ。任何唤醒仍需以 slot 0 的锁存 EOC 判断是否取得结果。相邻槽状态和温控样本新鲜度门槛继续由各自逻辑校验。
- 超时日志区分 mailbox 就绪、槽位禁用、旧状态清除、转换完成及本次结果清除应答，附本次读取期间的 IRQ 增量。采样失败仍使温控样本无效，保护继续生效。

## 真机证据边界

`battery-47` 捕获 `HS=1`、`REQUEST=0`、`STATUS1=0`、`EOC=0`、`ERRORS=0`、父 IRQ 未屏蔽。这些是在返回超时后读取的值。宿主可用两条路径产生同一快照。一条是请求已消费但一直没有 EOC，另一条是已读到转换结果、清除应答超过 15 ms，随后在日志读取前完成。旧日志未标出阶段，累计 IRQ 数也不能用于判断该次请求。真机首次超时的具体阶段仍待确认。[battery-47 现象](battery-47.md)

接入完成 IRQ 之前，`battery-44` 的 slot 轮询已抓到相同的五个 ADC 寄存器值。复核 53 组原厂正常转换从请求到读回数据的完整记录，中位值为 884 µs，范围为 694–1618 µs。现有证据不足以把现场超时归因于 IRQ 丢失或 500 与 520 ms 的预算差异。[battery-44 轮询结果](battery-44.md#plq110--23g90-真机结果)

## 验证

Clang 和 GCC ASan／UBSan 宿主回归通过，覆盖截止点 EOC、十个原厂等待周期、IRQ 在挂入等待前到达、其他槽位中断、转换与清除应答超时、迟到样本隔离、槽位恢复及 SDP 保护逻辑。23G90 内核编译并链接 104／104 个单元。本轮验证截至宿主与内核构建。
