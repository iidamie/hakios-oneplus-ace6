# Apple 服务 04 · FPFS 普通文件占位与回填

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 可写 APFS Data 卷。独立 `apple-services` 分支实现了普通文件的无本地数据占位、原 inode 回填与临时文件数据流移入。占位标志和逻辑大小可随卷重开恢复，清除占位时保留已写入的数据。命令布局、授权与并发行为见 [APFS File Provider 分析](../analysis/apfs-fpfs.md#无本地数据的普通文件与回填)。

## 宿主验证

- Clang 与 GCC 均使用 ASan 和 UBSan 运行 `apfs-wtest dataless`。覆盖参数错误、重复设置与清除、标志和属性保护、逻辑大小与零本地分配、普通稀疏文件、未完成回填的提交与重开、原地写入后的内容、extent 搬移后的物理块和空洞，以及目录统计。
- 两套编译器均运行 `dir-stats`、`sync-root`、500 次常规 `ops2` 和 800 次启用目录统计与延迟提交的 `ops2`。涉及随机孤儿的镜像经 `purge` 后检查。10 个镜像通过独立 `apfsck` 的结构检查，其中包括仍带占位记录的镜像。apfsprogs 版本为 `1bd1c1c2140d13d1b6d2e03379316572bee70aa3`。
- Direct Metal 的 arm64e 内核编译并链接了 107 个单元。宿主检查了链接后的 SET／UNSET、extent 搬移及 XNU resolver 相关符号。

本轮使用合成 APFS 镜像。真机上的 File Provider 权限、resolver 往返、跨进程并发和 UBC 映射行为待验证。包目录、分段回填和本地数据驱逐留作后续阶段。
