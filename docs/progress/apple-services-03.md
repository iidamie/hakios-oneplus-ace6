# Apple 服务 03 · APFS 目录统计

本轮面向 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03。在独立的 `apple-services` 工作树，为可写 APFS Data 卷实现 FPFS 目录统计的启用、查询和递归代数。统计随 APFS 写事务保存，支持已有内容和嵌套启用。私有命令布局、统计规则和存储方式见 [APFS File Provider 分析](../analysis/apfs-fpfs.md)。

## 宿主回归

- Clang 和 GCC 均用 ASan 与 UBSan 运行 `apfs-wtest dir-stats`。检查已有目录、嵌套启用、重复启用、普通文件请求、稀疏块分配、截断、复制数据、硬链接主路径转移、重命名交换、覆盖保留孤儿和提交后重开。宿主核对了统计查询与 vnode 属性共用的代数读取逻辑。
- 两套编译器均通过 `apfs-wtest sync-root` 和 500 次常规 `ops2`。使用 `APFS_WTEST_DIR_STATS=1 APFS_WTEST_DEFER=1` 各执行 800 次随机操作，每批操作后及重开时比较维护中的目录与宿主模型。
- Clang 使用种子 71，GCC 使用种子 93，追加各 1,000 次启用目录统计的随机操作。两轮均逐批核对模型并通过重开校验。
- 10 个测试镜像均通过独立 `apfsck` 检查。涉及孤儿的用例先执行 `apfs-wtest purge`。使用的 apfsprogs 版本为 `1bd1c1c2140d13d1b6d2e03379316572bee70aa3`。

- Direct Metal 的 arm64e 内核编译并链接了 107 个单元。宿主检查了最终内核中的统计启用、查询、递归代数和写入更新符号。

回归使用合成 APFS Data 镜像。File Provider 通过真机 vnode 调用接口、真实 iCloud Drive 同步以及映射写入的端到端行为待验证。
