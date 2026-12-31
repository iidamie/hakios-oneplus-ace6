# battery-70 · 原厂 ufcsd 兼容环境验证

- 23G90 当前的 exec 路径没有 ELF 激活器。使用实际 PLQ110 上的加载器、Android Runtime APEX、system 和 vendor 库，已在 WSL 隔离用户态和独立 ARM64 Linux 客体分别运行未修改的 `ufcsd`。两种环境均通过缺失端点重试和退出测试。[加载依赖与测试边界](../analysis/battery-70.md)
- 已生成仅供本地使用的 UTM SE 客体夹具。客体和归档回读通过宿主检查。夹具没有真实认证端点，暂无 23G90 上的客体执行和会话认证结果。真机验收待客体与电池 worker 桥接后集中进行。
- Clang／GCC ASan、UBSan 的 UFCS 和电池回归通过，每套另含 1360 项 UFS 夹具。复用 battery-69 的内核及 5 V 载荷，本轮未在 PLQ110 启动该载荷。
