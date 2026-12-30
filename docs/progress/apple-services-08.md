# Apple 服务 08 · FPFS 延迟标记、空间统计与包目录逐出

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 可写 APFS Data 卷。本轮在独立 `apple-services` 分支接入 File Provider 的延迟标记、卷级分类统计、文件和目录可清理字节查询，以及占位目录直属成员的忙检查。单文件可凭有效准备头直接逐出，再沿既有入口回填。[接口与调用链分析](../analysis/apfs-fpfs.md#延迟标记空间查询与包目录逐出)

## 宿主验证

- Clang 和 GCC 均启用 ASan 与 UBSan。`apfs-wtest purge-stats IMAGE` 覆盖延迟标记重开、到期边界、取消、分类和 UID 过滤、文件和子树范围、稀疏分配字节、孤儿排除、包目录清空及原 inode 的直接逐出与回填。保留即时标记的镜像也覆盖了原有 16 字节记录格式。
- 两套编译器均通过上一轮的 `evict`、`dataless-ranges`、`dataless-dir` 及各自的保留占位模式，以及 `dataless`、`dir-stats`、`sync-root`、两组 `ops2` 和 `purge`。第二组 `ops2` 启用 `APFS_WTEST_DIR_STATS=1`。
- 独立 `apfsck`（`1bd1c1c2140d13d1b6d2e03379316572bee70aa3`）通过 24 张镜像中的 22 张。余下两张是保留包目录占位的镜像，宿主专项通过，独立检查器仍报 `Inline compressed file: size is too big.`。
- Direct Metal arm64e 内核完成 107 个编译单元的编译和链接。

用空 Data 卷镜像运行 `purge-stats`，沿用既有宿主 APFS 构建和镜像生成方式。[复现说明](apple-services-06.md#宿主验证)

## 兼容范围与待验项

本轮验证限于宿主。XNU vnode 使用计数、访问权限、UBC 与 resolver，以及 File Provider 和 iCloud Drive 的实际端到端行为仍待真机验证。自动按卷容量触发清理、强制撤销打开的成员和推测下载等私有策略保留为未覆盖范围。
