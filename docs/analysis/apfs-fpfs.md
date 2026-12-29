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

## 完整云盘还需要的能力

| 能力 | 后续需要确认 |
| --- | --- |
| 无本地数据的占位文件 | 现有可写 APFS 不保留 `UF_COMPRESSED`。需要设计占位元数据与 vnode 状态的原子切换，接入 XNU 的 materialization 请求，并验证并发读取、缓存失效和回填失败的行为。 |
| 可清理状态与本地空间回收 | 现有 `MARK_PURGEABLE` 兼容分支没有回收行为。需要核对 FPFS 的标志、统计与清理调用，并验证回收后仍能重新下载。 |

File Provider 注册域、占位文件回填和 iCloud Drive 端到端同步需另行验证。 [同步根宿主结果](../progress/apple-services-02.md) · [目录统计宿主结果](../progress/apple-services-03.md)
