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

## 完整云盘还需要的能力

| 能力 | 后续需要确认 |
| --- | --- |
| 目录统计 | 红魔 HFSX 的目录统计返回零值。APFS 需要先确认 23G90 调用者使用的字段，再实现可随写入、重命名和删除更新的子树统计与代数。 |
| 无本地数据的占位文件 | 现有可写 APFS 不保留 `UF_COMPRESSED`。需要设计占位元数据与 vnode 状态的原子切换，接入 XNU 的 materialization 请求，并验证并发读取、缓存失效和回填失败的行为。 |
| 可清理状态与本地空间回收 | 现有 `MARK_PURGEABLE` 兼容分支没有回收行为。需要核对 FPFS 的标志、统计与清理调用，并验证回收后仍能重新下载。 |

宿主可验证同步根的磁盘语义。File Provider 注册域、占位文件回填和 iCloud Drive 端到端同步需另行验证。 [本轮结果](../progress/apple-services-02.md)
