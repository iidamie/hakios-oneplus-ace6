# APFS 冷用户页写入

PLQ110 运行 23G90 时，`locationd` 向 `allSecondaryCombined` 写入 60 字节返回 `EFAULT`，随后收到 `SIGABRT`。目标写入路径可经 `cluster_write()` 和物理 `uiomove()` 到达 `bcopy_phys_internal()`。

跨越用户缓冲区和每 CPU 物理窗口时，旧实现可能在关闭抢占期间访问冷用户页，使缺页处理失败。修复在这条路径使用 256 字节的栈缓冲区，在物理窗口关闭后访问用户页。直映路径、拷贝窗口释放和错误传播沿用原有语义。[K90 修复](https://github.com/iola1999/hackios-xnu-kernel/commit/cd05547fefbb174bd60eb919476e5ac323576c52)

Clang 和 GCC 的 ASan/UBSan 回归覆盖读写两个方向、跨页、错误传播、窗口释放、直映和物理页互拷。motion-25 在 PLQ110 的 23G90 RAM 启动中用同一载荷仅替换物理拷贝对象，此前失败的写入正常返回，未观察到同类 `EFAULT` 或 `locationd` 重启。motion-27 再次未见同类错误。用于取证的对象保存在本地。稳定分支包含上述修复和生产构建入口。

设置中定位服务仍可能卡住，详见[运动驱动记录](../progress/motion-14.md#发布范围与待解决问题)。
