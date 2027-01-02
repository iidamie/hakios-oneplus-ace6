# battery-93 · PLQ110 原厂充电驱动对照

- 确认第三方 `fopbatt` 安装时直接替换 `vendor_dlkm` 的充电驱动，停用 KernelSU 模块本身无法建立原厂运行基线。从本地备份取得原厂副本，反汇编核对了 SC8517 启停、看门狗回调和公共层温度选择。[来源与反汇编结果](../analysis/battery-93.md)
- 在 PLQ110 Android 的电脑 SDP 会话中验证了独立采集进程、SC8517 全寄存器过滤、同步供电和温度采样、日志回传及清理。预检窗口内没有目标总线事务，tracefs 计数器无丢失。原厂采集入口已验证能拒绝带第三方驱动的设备。两次物理换线及看门狗带载行为待原厂运行环境验证。
- 本轮完成了 Android 只读取证。HakiOS 驱动源码和 23G90 载荷沿用 [battery-92](battery-92.md) 的开发状态，最近真机结果仍为 [battery-90](battery-90.md) 的空载 BYPASS。
