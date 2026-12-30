# Apple 服务 07 · FPFS 可清理状态与本地空间回收

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 可写 APFS Data 卷。本轮在独立 `apple-services` 分支实现普通文件的可清理标记、取消、逐文件查询和单文件空间回收。回收保留同一 inode 和逻辑大小，提交后可按已有流程回填。[23G90 调用链与实现边界](../analysis/apfs-fpfs.md#普通文件可清理状态与本地空间回收)

## 宿主验证

- Clang 和 GCC 启用 ASan 与 UBSan，均通过 `apfs-wtest evict IMAGE` 和 `apfs-wtest evict IMAGE --keep-evicted`。覆盖标记与更新、取消、重开、错误长度、错误同步根、硬链接、不可变文件、资源分支、同长度修改撤销标记及重复逐出。专项在检查点写入中注入失败，重开仍能读取原内容和标记。正常提交后验证稀疏文件实际归还 127 个 4 KiB 数据块、目录分配统计归零，以及在原 inode 回填并再次重开后读回相同内容。
- 两套编译器均通过 `dataless-ranges`、保留分段占位、`dataless-dir`、`dataless`、`dir-stats`、`sync-root`、两组 `ops2` 及 `purge`。独立 `apfsck`（`1bd1c1c2140d13d1b6d2e03379316572bee70aa3`）通过 20 张镜像，其中四张覆盖单文件回收和回填。两张保留包目录占位的镜像通过宿主专项，独立检查器仍报告之前记录的 `Inline compressed file: size is too big.`。
- Direct Metal arm64e 内核完成 107 个单元的编译和链接。

可按上一轮的宿主构建选项复现回归。两个回收专项分别使用新建的空 Data 卷镜像。[宿主构建与镜像生成方式](apple-services-06.md#宿主验证)

## 待验证

本轮在宿主执行。实际 File Provider 进程权限、UBC 缓存与并发、逐出后由 resolver 重新下载和 iCloud Drive 端到端流程仍待真机验证。卷级批量统计、延迟清理策略和包目录逐出留待后续适配。
