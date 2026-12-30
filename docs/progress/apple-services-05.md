# Apple 服务 05 · FPFS 目录与包目录占位回填

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 可写 APFS Data 卷。独立 `apple-services` 分支补齐普通目录与包目录的占位、逻辑属性、目录 resolver 及原 inode 回填。回填可以替换或加入本地成员，清除占位后以本地目录为准。编码、系统调用和错误语义见 [APFS File Provider 分析](../analysis/apfs-fpfs.md#普通目录与包目录占位)。

## 宿主验证

- Clang 和 GCC 启用 ASan 与 UBSan，均通过 `apfs-wtest dataless-dir`。覆盖两种目录编码、包大小与子项数字段、已有成员、占位载荷更新、非法输入、普通 xattr 操作保护、成员替换、部分回填后重开、正式发布及目录统计。
- 两套编译器均通过 `dataless`、`dir-stats`、`sync-root`、500 次常规 `ops2`、800 次启用目录统计与延迟提交的 `ops2`，并运行 `purge`。独立 `apfsck` 通过 12 张镜像的检查，含完成回填并清除目录占位的镜像。
- 两套编译器另运行了保留占位的 `dataless-dir IMAGE --keep-placeholders`。写入器成功重开并校验记录。独立 `apfsck`（`1bd1c1c2140d13d1b6d2e03379316572bee70aa3`）在两张保留镜像上将 package 头部的组合字段当成普通压缩文件大小，报 `Inline compressed file: size is too big.`。这些镜像的占位编码由宿主专项校验。
- Direct Metal 的 arm64e 内核完成 107 个单元的编译与链接。链接产物包含目录 LOOKUP、READDIR、占位状态转换和 XNU 的目录 resolver 发送路径。

验证使用合成镜像和宿主构建。File Provider 的真机权限、目录 resolver 往返、多进程重入与 iCloud Drive 包目录同步待验证。分段回填与本地空间回收仍待适配。
