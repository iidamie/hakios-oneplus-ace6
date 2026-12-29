# Apple 服务 02 · APFS 同步根

本轮以 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 为目标，在 `apple-services` 分支实现 FPFS 同步根注册、查询和磁盘持久化。接口、存储选择和剩余能力见 [APFS File Provider 分析](../analysis/apfs-fpfs.md)。

目录枚举回归发现，B 树比较器把目录键的 4 字节哈希读成了 8 字节。改动将读取宽度修正为 4 字节，并将更新后的 APFS 写入逻辑与 B 树对象纳入 Ace 6 内核链接。

## 宿主验证

- Clang 和 GCC 均使用 ASan 与 UBSan 运行 `apfs-wtest sync-root`，检查嵌套同步根、主路径查询、重命名、重复设置、清除、删除和重新打开卷。普通文件标记请求返回 `ENOTDIR`。
- 两套编译器各执行 500 次 APFS 写入回归，并清理遗留的 2 个孤儿 inode。独立 `apfsck` 检查通过。
- Direct Metal 的 arm64e 内核完成 106 个编译单元的构建和链接，并核对了新同步根符号。
- 使用新内核、System03 和 `--apple-services drive` 生成离线 XNUP，辅助卷内的 `bird` 和 `FileProvider` 保留原厂 Mach 服务，按需启动。

验证使用合成 APFS 镜像以及既有的 PLQ110 构建输入。真机测试待安排。
