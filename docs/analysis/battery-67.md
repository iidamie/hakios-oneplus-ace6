# PLQ110 原厂 UFCS 动态请求与 SC8517 看门狗

## 真机启动与运行

在 PLQ110 原厂 Android 上把线从电脑换到原装适配器，再换回电脑。安装的 `oplus_chg_v2.ko` 与本轮反汇编模块 SHA-256 一致。日志覆盖 53% 到 59% 的原厂 UFCS 充电会话。适配器 PDO 分别为 3300–5000 mV／500–6000 mA 和 5000–11000 mV／500–10950 mA，步长为 20 mV 和 50 mA。

- 原厂先请求 5000 mV／800 mA，再根据 PMIC 有线 VBUS 和最高电芯电压依次请求 7000、8000、8100、8200 mV。最后测得 8206 mV，进入以 8150 mV 为下界、宽 300 mV 的 BYPASS 启动窗口。原厂 ADSP 调整后等待 100 ms 再检查，启动 MOS 后约 500 ms 读回工作状态。安装模块的 `sc8517_cp_get_vin()` 从有线充电主题取得 VBUS。[原厂 UFCS 驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c)
- MOS 工作确认后，普通 OnePlus 分支向 ADSP 请求 11000 mV，以约 200 ms 的工作节拍根据曲线调整电流。日志记录了 800 → 1000 → 1200 → 1400 → 1600 mA，目标下降后转为 600 → 500 mA，再逐步恢复。请求电压与源端实测电压各自独立，最高同次源端采样是 9740 mV／9180 mA，约 89.4 W。120 W 为适配器标称上限。
- ADSP 接收两个独立的 SET，电压和电流分别对应 USB 属性 `0x37` 和 `0x38`。原厂在发送前等待 `0x70` power-ready，收到两条 SET 的成功应答后更新上次请求。源码与安装模块均将 power-ready、PDO 列表就绪和认证视为不同事件。SC8517 的 `CP_SET_IIN` 在安装模块中直接返回，原厂实际通过 ADSP 改变源端请求。[原厂 ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

## 物理看门狗

独立 tracefs 实例按 I²C bus 6、地址 `0x69` 和寄存器 `0x02`、`0x04`、`0x2c` 保留原厂 SMBus 事务。环形缓冲区覆盖了 62 个早期事件，保留下来的 501 次 MOS 开启读回横跨 92.898 秒，最大相邻间隔为 516 ms。这段窗口内没有 `0x04` 写入，退出时看到 MOS 关断和 `0x04 = 0x06`。原厂日志同时记录虚拟泵的 5000 ms 看门狗配置返回 `-EOPNOTSUPP`，与安装模块分发表及板级设备树一致。原厂 SC8517 启动写入 `0x36` 的顺序仍由安装模块确认。现有采样无法区分是否由芯片内部计时、其他寄存器访问或其他机制维持物理看门狗。[SC8517 原厂驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c)

## 接入范围

宿主模型复用 BYPASS 启动电压计算和会话保护监控，按已应答的 PDO 计算下一步。曲线允许逐档调整，温控、阻抗和源端硬上限立即限制输出请求。复现用例涵盖原厂启动、电流上升和回落、PDO 量化、4000 mA 阻抗检查及会话失效。模式 11 接收并记录 power-ready，保持 5 V 能力探测。高功率执行仍需可在 23G90 运行的原厂认证提供方、完整曲线与外壳温度发布、两条 SET 的部分失败处理和 SC8517 实机保护验收。[原厂认证判决](battery-64.md#认证提供方与固件判决)
