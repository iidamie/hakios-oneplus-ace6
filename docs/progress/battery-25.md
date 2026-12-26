# battery-25 · 电池健康持久化和诊断工具

从 PLQ110 原厂 Android 回读到深放电计数为 1。OnePlus 驱动在最低电芯电压、电流和连续样本满足分温区条件时递增该计数，此时系统仍在运行。它不能直接提供 iOS 所需的电池意外断电计数。原厂电量计 HAL 已公开的寿命统计包括极值电压、电流和温度，尚无证据证明这些字段能提供 `TotalOperatingTime` 或 `WeightedRa`。[OnePlus 深放电判定](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/mms/gauge/oplus_sili.c#L2890-L2940) · [OnePlus SN28 寿命统计](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/gauge_ic/oplus_hal_sn28z729.c#L3376-L3405)

在 Android 下对未挂载的 Darwin Data 做限量只读回读，确认健康容器缺失。23G90 的数据采集器要求有效电池序列号才会进入其目录初始化路径，原厂 Android 两项电池序列号接口的返回内容均为空。设置页更早就因性能管理状态为 `0` 进入等待。健康记录与 BDC 的后续失败需要在该状态有真实来源后分别验收。[23G90 调用链](../analysis/battery-21.md#电池健康)

## 验证

- 从 K90 导入 `tools/dsc/` 和共享缓存宿主回归，保留 APSL 2.0 和来源。排除缓存中的 `.a2s` 符号侧文件。虚表扫描按映射的 slide-info 解释指针，避免将无重定位布局的常量误作候选。10 项宿主回归通过。
- 使用本地 23G90 缓存定位并抽取 `PowerlogLiteOperators`，还原 89,868 个指针。Capstone 与 LLVM 均读到管理状态通知回调的同一段指令。QuartzCore 虚表扫描和样本槽位查询通过。验证范围为宿主和 Android 只读取证。本轮没有重建 System03 或启动 Darwin。电池健康详情继续待验证。
