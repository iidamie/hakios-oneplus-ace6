# Ace 6 的 APFS File Provider 支持

PLQ110 的 System03 将 `/private/var` 挂载到可写 APFS Data 卷，写入走 `apfs_rw.c` 与 `apfs_fsw.c`。Ace 6 已有扩展属性、通过独立数据块实现的克隆，以及基于 inode 的重命名。红魔 NX789J 在 `6007a0e` 为 HFSX 补了 FPFS 兼容层，里面的命令布局可以用于对照。其同步根表保存在 HFS 扩展属性中，Ace 6 则使用 APFS inode 定义的 `INODE_IS_SYNC_ROOT`。 [红魔实现](https://github.com/GIT-LINCC/nx789j-hakios-ios26/commit/6007a0e5ab3a39da04f8ce29e3003778f717166b) · [Apple File System Reference](https://developer.apple.com/support/downloads/Apple-File-System-Reference.pdf)

## 同步根接口

| 命令 | Ace 6 可写 APFS 行为 |
| --- | --- |
| `SYNC_ROOT_SET_FLAG` | 由目录所有者或 root 设置和清除。只读卷、不可变目录和仅追加目录拒绝修改。标志随现有 APFS 事务提交。 |
| `SYNC_ROOT_GET_FLAG` | 查询当前目录是否带同步根标志。 |
| `GET_SYNC_ROOT_ID` | 从父目录起查找最近的同步根。 |
| `GET_SYNC_ROOT` | 从当前对象起查找最近的同步根，可返回目录自身。XNU 的 `nspace.complete` 使用此接口确认解析请求的目标目录。 |

目录的扩展属性标志会返回 `EF_IS_SYNC_ROOT`。查找依据写入树中的当前父 inode，重命名后可直接读到新结果。普通文件带多个硬链接时遵循 Ace 6 的主链接规则。查找不会跨卷，没有找到同步根时返回 ID 0。 [XNU 12377.121.6 VFS](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/vfs/vfs_syscalls.c)

## 目录统计接口

对照本地 iOS 26.6.2（23G90）的 `FileProvider`、`FileProviderDaemon`、`iCloudDriveCore` 和 APFS 内核模块，确认了以下输入与返回值。红魔 HFSX 的对应命令返回零值，字段语义以 23G90 的读写位置为准。 [红魔实现](https://github.com/GIT-LINCC/nx789j-hakios-ios26/commit/6007a0e5ab3a39da04f8ce29e3003778f717166b)

| 接口 | Ace 6 可写 APFS 行为 |
| --- | --- |
| `MAINTAIN_DIR_STATS`（`0x80084a02`） | 目录所有者或 root 可以启用，23G90 调用方传入 8 字节零值。首次启用时统计已有内容。重复启用保留原代数和统计值。 |
| `GET_DIR_STATS`（`0xc0284a20`） | 请求为 40 字节。偏移 `0x00` 为标志，最低位为 1 时只查询已启用目录，否则允许递归枚举。返回的条目数、分配字节数和递归代数分别位于 `0x10`、`0x18` 和 `0x20`。 |
| `ATTR_CMNEXT_RECURSIVE_GENCOUNT` | 已启用目录读取同一个 64 位代数，未启用目录返回 0。File Provider 的子树变更检测与 XNU 的 `nspace.complete` 分别通过这两条接口读取代数。 |

统计条目包含递归子目录和普通文件，硬链接的条目与数据块归入主链接所在路径，文件写入也会推进其他链接路径上已启用目录的代数。统计使用已分配的数据流块大小，排除空洞、资源分支与扩展属性的字节。目录项、文件内容或资源分支变更会推进相关代数。只改普通扩展属性或时间戳的操作保留原代数。 [XNU 12377.121.6 vnode 属性](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/sys/vnode.h)

启用后的统计值保存在 Ace 6 自用的 APFS 文件系统扩展属性中，与文件树的修改一起提交。该布局支持嵌套启用、提交后重开和单记录查询，避免依赖原厂 APFS 跨目录统计记录链。首次启用已有内容的目录，或允许枚举的未启用查询，需遍历相应子树。这个记录布局由当前 Ace 6 写入器维护，使用较早版本或其他 APFS 写入器修改同一卷后，已有记录可能过期。 [Apple File System Reference](https://developer.apple.com/support/downloads/Apple-File-System-Reference.pdf)

## 无本地数据的普通文件与回填

对照 iOS 26.6.2（23G90）的 APFS 内核模块和 `FileProvider`，确认 `_fset_dataless_cmpfs_xattr` 传入用户地址和长度，`fpfs_unset_dataless_cmpfs_attrs` 传入 4 字节零值。原厂 UNSET 处理函数不读取该值。`fpfs_materialize` 有原 inode 写入和通过 `F_MOVEDATAEXTENTS` 搬入临时文件数据两条路径，也会以 `XATTR_SHOWCOMPRESSION` 移除压缩扩展属性。[XNU 12377.121.6 的 fcntl 实现](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/kern/kern_descrip.c)

| 接口 | Ace 6 可写 APFS 行为 |
| --- | --- |
| SET（`0x80104a39`） | 接受 16 至 3802 字节的载荷。普通文件头的 magic 为 `0x636d7066`，type 为 `0x80000001`，后接 64 位逻辑大小和可选元数据。普通文件须为单链接且数据流为空。重复提交相同载荷保留当前状态。 |
| UNSET（`0x80044a7a`） | 清除占位状态并以本地数据流为准。持有 `com.apple.private.vfs.dataless-manipulation` 的调用方也可以用带 `XATTR_SHOWCOMPRESSION` 的属性移除完成同一转换。 |
| `F_MOVEDATAEXTENTS`（`69`） | 沿用 XNU 对私有权限、两个文件描述符和写权限的检查。可将临时文件的独占 extent 移入同卷空占位文件。移动保留数据块和空洞，更新 extent 所属流、两个 inode 和目录统计。目标保持占位，直到清除状态。 |

占位的 `SF_DATALESS`、`UF_COMPRESSED`、逻辑大小与 `com.apple.decmpfs` 随事务持久化。新占位的本地分配为零，回填中的目录统计反映实际分配的块。普通 flags 与 xattr 操作受限，避免占位状态被拆开修改。SET 和 UNSET 都保留原厂的 dataless-manipulation entitlement 检查，并检查目标的写权限及不可变、仅追加状态。

普通的读、写、截断和 mmap 检查走 XNU 的 namespace resolver。同一个 vnode 上的并发请求可共享一次回填。调用发生在文件系统锁外，返回后重新检查 inode 和占位状态。具有 XNU 授权的回填进程可以原地写入或截断，UNSET 先同步已写入的页面。页入路径不会在 VM 回调中等待用户态。请求按全量回填处理。仍带占位标志时读取返回错误，原 vnode 若在回填期间被替换则返回 `ESTALE`。[XNU 12377.121.6 的 namespace resolver](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/vfs/vfs_syscalls.c)

为避免 mmap 检查与映射建立之间的竞态，经过 mmap 检查的 vnode 在回收前拒绝新建占位和数据流迁移。调用方的真实请求顺序、并发等待、UBC 页面和 iCloud Drive 端到端结果待真机验证。[占位与回填宿主结果](../progress/apple-services-04.md)

## 普通目录与包目录占位

iOS 26.6.2（23G90）的 APFS SET／UNSET 与普通文件共用命令。普通目录用 type `0x80000001`，大小字段保存逻辑子项数。包目录用 type `0x80000002`，字段低 40 位为包的逻辑总字节数，高 24 位为包根的逻辑子项数。两种目录都将完整载荷保存在 `com.apple.decmpfs`。包根也可以先有本地成员，SET 和后续载荷更新均保留这些成员。[XNU 12377.121.6 的 decmpfs 格式](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/sys/decmpfs.h)

| 接口 | Ace 6 可写 APFS 行为 |
| --- | --- |
| `ATTR_DIR_ENTRYCOUNT` | 占位时返回头部的逻辑子项数。清除状态后返回当前目录的实际子项数。 |
| `GET_DIR_STATS` | 保留维护模式的检查。包目录占位时，成功查询的字节字段采用包头里的逻辑字节数，递归计数和代数来自现有统计。写入器内部仍按实际目录项和分配块维护统计。 |
| 子项查找与枚举 | 分别发送带路径分量的 LOOKUP 和目录 READ 请求。resolver 在挂载锁外调用，授权进程可以直接读取本地目录记录并执行回填。成功返回后重新检查原 vnode，失效的目录返回 `ESTALE`，已经更新为另一占位状态时返回 `EAGAIN`。 |

23G90 的 `fpfs_materialize` 枚举目的目录以清除旧成员，再枚举暂存目录并通过 `renameatx_np` 搬入成员。该流程可复用 Ace 6 的同卷目录操作。UNSET 或带 `XATTR_SHOWCOMPRESSION` 的授权移除负责发布内容，失败和重试期间可保留原目录 inode 与占位状态。`fpfs_pkg_promote` 使用 FinderInfo 与包标记扩展属性。占位目录的本地子树克隆返回 `ENODATA`，避免生成不完整的副本。[目录占位与回填宿主结果](../progress/apple-services-05.md)

## 完整云盘还需要的能力

| 能力 | 后续需要确认 |
| --- | --- |
| 分段回填 | 23G90 使用独立的 APFS 命令。需要确认区间查询、提交和并发读写的状态转换。 |
| 目录回填真机验证 | 核对包目录子项计数、枚举与文件搬入的真实调用顺序，覆盖 resolver 重入、并发和中断重试。 |
| 可清理状态与本地空间回收 | 现有 `MARK_PURGEABLE` 兼容分支没有回收行为。需要核对 FPFS 的标志、统计与清理调用，并验证回收后仍能重新下载。 |

File Provider 注册域、占位文件回填和 iCloud Drive 端到端同步需另行验证。 [同步根宿主结果](../progress/apple-services-02.md) · [目录统计宿主结果](../progress/apple-services-03.md)
