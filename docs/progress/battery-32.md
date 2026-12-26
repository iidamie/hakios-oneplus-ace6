# battery-32 · PLQ110 USB-C 双路热敏电阻采样

在 [SDP 资格模式](battery-31.md) 接入原厂 USB-C 双路热敏电阻。采样使用 PMK8550 ADC5 SDAM0 的立即转换槽，通过共享 SPMI 仲裁器访问。充电控制仍处于资格验证阶段。

## 原厂对照

- PLQ110 运行设备树将左右连接器热敏电阻映射到 SID 7 的 `0x4a` 和 `0x5e`，两路均为 Gen4、1:1 预缩放、200 µs 建立时间。真机提取的 ADC 模块和 OnePlus 源码一致使用 SDAM0 的立即转换配置、EOC 状态和清除请求。[OnePlus ADC5 驱动](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-spmi-adc5-gen3.c#L401-L614)
- Android 同一轮只读采集的两路 IIO 值为 910250 和 907720 µV。虚拟 Buck 下一次读取为 910 和 907 mV，与实机模块中 `10 / 10000` 的单位换算一致。设备树选择 `855` 温度表，这一对读数均落在 26 °C 的区间。[Qualcomm 电压校准](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/6028f47faddaa27700f8dd3a1d83906ea8f27170/drivers/iio/adc/qcom-vadc-common.c#L1083-L1110) · [OnePlus 855 曲线](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/op_charge.h#L190-L485)

## 实现与验收范围

- `--battery-sdp-qualify` 在识别 SDP 后异步采样，ADC 的等待移出 ADSP 电池和音频工作线程。只使用 AP 拥有的 SDAM0 通道，保留其他 ADC 槽位。诊断模式使用原厂 EOC 状态回退路径，采样节拍随现有遥测轮询。
- 两路转换和 EOC 清除均成功才发布样本。断链、拔插、适配器变化、读取失败或样本过期会取消资格。转换超时或应答不明时，先收取并清除旧槽结果，再允许使用该槽进行新测量。
- Clang 和 GCC 的 ASan/UBSan 回归覆盖双通道顺序、SPMI 错误、超时后迟到 EOC、其他槽位保留、清除失败和整条 `855` 曲线。既有电池、IOKit、SMC 与启动参数回归通过。23G90 内核完成 102 个单元编译与链接。
- 本轮在原厂 Android 只读采样，未启动 Darwin，也未生成新的 XNUP。充电使能仍需要实机确认热敏电阻引脚状态和 ADC 读取，并接齐原厂的常态温度监控、降流、过热挂起、放电及恢复。单个采样周期的正常读数不会解除 `ACE6_SDP_CONNECTOR` 阻止条件。
