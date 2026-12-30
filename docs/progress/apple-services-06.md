# Apple 服务 06 · FPFS 分段回填

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 可写 APFS Data 卷。独立 `apple-services` 分支实现文件占位区间的打洞、导入、本地覆盖查询和发布。读操作可直接取得已回填字节，并通过 XNU resolver 请求缺失区间。分段导入使用独占块复制，源空洞在目标中按已分配零块保存。[调用链与持久化布局](../analysis/apfs-fpfs.md#普通文件分段回填)

## 宿主验证

- Clang 和 GCC 启用 ASan 与 UBSan，均通过 `apfs-wtest dataless-ranges IMAGE` 和 `dataless-ranges IMAGE --keep-partial`。覆盖乱序导入、重叠区间打洞与重试、非法和溢出范围、稀疏源、非整块尾段、失败事务重开、源文件独立性、提前 UNSET 拒绝、全量回填切换及目录统计。
- 两套编译器均通过 `dataless-dir`、`dataless`、`dir-stats`、`sync-root`、500 次常规 `ops2`、800 次启用目录统计和延迟提交的 `ops2` 以及 `purge`。独立 `apfsck`（`1bd1c1c2140d13d1b6d2e03379316572bee70aa3`）共通过 16 张镜像，包含两张保留分段占位的镜像。另两张保留包目录占位的镜像通过宿主专项，独立检查器仍报上一轮记录的 `Inline compressed file: size is too big.`。
- Direct Metal arm64e 内核完成 107 个单元的编译和链接。链接产物中的 vnode 读取路径包含分段查询与 resolver 调用，ioctl 路径包含打洞、导入及 seek。

复现时将 `APFS_SRC` 指向 `common/fs/apfs`，运行内核仓库内的 `common/tools/apfs/build-wtest.sh`，以 `TOOL_CFLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie'` 构建。使用同目录 `mkapfs.py --slack 32768` 为每项测试生成空 Data 卷。常规 `ops2` 使用参数 `500 37 10`，统计回归使用 `800 41 10` 并设置 `APFS_WTEST_DIR_STATS=1` 和 `APFS_WTEST_DEFER=1`。

验证使用合成镜像和宿主构建。File Provider 真机权限、resolver 往返、并发重入、UBC 及 iCloud Drive 端到端同步待验证。
