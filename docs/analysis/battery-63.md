# PLQ110 UFCS 认证服务接口与 BYPASS 保护

## 原厂服务接口

PLQ110 正在使用的 `ufcsd` 和 `oplus_chg_v2.ko` 与取证副本逐一核对 SHA-256。原厂 Android 的 oneshot 服务以 `system` 身份打开 `/dev/ufcs_dev`。驱动和守护进程指令对照得到以下接口。[OnePlus 原厂驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_chg_ufcs.c)

| 操作 | 接口与完成含义 |
| --- | --- |
| 阻塞 `read()` | 返回 136 字节。命令和载荷长度各占 4 字节，随后是 128 字节命令缓冲。 |
| 材料请求 | 命令 1，载荷长 4 字节，内容为小端零起点提供方索引。守护进程调用自身的提供方例程填充响应。 |
| `ioctl(0x40016601)` | Linux 编码的长度字段为 1，原厂显式复制 16 字节。完成后内核标记材料已到达，并推进送往 ADSP 的工作。 |
| 服务退出 | 命令 0，载荷长 0。oneshot 进程可以正常结束。 |

原厂在服务初始化后可重复使用已供应的材料，包括 ADSP 重启时重新供应。适配器认证是另一层状态。高功率入口需要当前附件和当前 ADSP 生命周期的真实固件认证结果。USB 拔插、固件重启及传输丢失使旧会话结果失效。通知 `0x75` 仍只表示认证环节就绪。[原厂 ADSP HAL](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/charger_ic/oplus_hal_adsp.c)

## 23G90 接入条件

现有同机二进制的材料请求进入 `ufcsd` 内部例程。已核对的导入符号及 init 配置未发现独立认证 RPC。原厂二进制依赖 Android ELF 加载器和 Bionic。优先接入原厂支持的可移植提供方。如果保留现有 ELF，需要先具备可运行它的受控 Android 兼容环境，随后由受限桥接端点转交上述固定长度请求。桥接需验证请求长度、限制为单一授权提供进程，并保留由 ADSP 处理当前附件认证的职责。当前 23G90 缺少可运行的提供方及其桥接，原厂材料回调与真实认证尚未接入。

## SC8517 与动态电流约束

低层 BYPASS 例程按安装模块的顺序配置模式、启动 MOS 和设置物理 1000 ms watchdog。启动失败时关断并读回。停止时先确认 MOS 已关，再关闭 watchdog，无法读取关断状态时继续保留所有权。当前只有宿主 GENI 模型调用启停例程。原厂虚拟泵的 ADSP 子设备另有 watchdog 续期，PLQ110 树未启用独立 watchdog 工作项，原厂在充电监控工作内处理续期。该部分与传感器、设备中断和故障退出仍需在高功率状态机中集成。[SC8517 源码](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/voocphy/phy/oplus_sc8517.c)

PLQ110 的阻抗节点目录名为 `ufcs_input_impedance`，驱动按 `node_name` 绑定到 `ufcs_mos`。因此原厂用适配器实测电压与两倍最低电芯电压的差值除以源端电流，取十点平均再投票。达到 125、130 和 190 mΩ 时依次降到 10、8 和 5 A，达到 480 mΩ 产生停止投票。该输入需来自同一已进入 BYPASS 充电的会话。温区、SOC、最高电芯电压、源端能力和线材约束仍分别进入决策，最后按 PDO 步长向下取整。宿主用例验证阻抗计算及限幅，外壳温度输入和真实电流调节待集成。[阻抗驱动](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/oplus/kernel/charger/v2/oplus_impedance_check.c)
