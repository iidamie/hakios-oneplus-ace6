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

普通写入、截断和 mmap 检查请求全量回填。具有 XNU 授权的回填进程可通过原地写入、截断或移动临时文件的数据流完成全量回填，UNSET 同步已写入的页面。普通读可以分段请求，页入路径只在全量发布后进入 UBC。所有 resolver 调用在挂载锁外发出，返回后重新检查 inode 和占位状态。原 vnode 若在回填期间被替换则返回 `ESTALE`。[XNU 12377.121.6 的 namespace resolver](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/vfs/vfs_syscalls.c)

为避免 mmap 检查与映射建立之间的竞态，经过 mmap 检查的 vnode 在回收前拒绝新建占位和数据流迁移。调用方的真实请求顺序、并发等待、UBC 页面和 iCloud Drive 端到端结果待真机验证。[占位与回填宿主结果](../progress/apple-services-04.md)

## 普通目录与包目录占位

iOS 26.6.2（23G90）的 APFS SET／UNSET 与普通文件共用命令。普通目录用 type `0x80000001`，大小字段保存逻辑子项数。包目录用 type `0x80000002`，字段低 40 位为包的逻辑总字节数，高 24 位为包根的逻辑子项数。两种目录都将完整载荷保存在 `com.apple.decmpfs`。包根也可以先有本地成员，SET 和后续载荷更新均保留这些成员。[XNU 12377.121.6 的 decmpfs 格式](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/sys/decmpfs.h)

| 接口 | Ace 6 可写 APFS 行为 |
| --- | --- |
| `ATTR_DIR_ENTRYCOUNT` | 占位时返回头部的逻辑子项数。清除状态后返回当前目录的实际子项数。 |
| `GET_DIR_STATS` | 保留维护模式的检查。包目录占位时，成功查询的字节字段采用包头里的逻辑字节数，递归计数和代数来自现有统计。写入器内部仍按实际目录项和分配块维护统计。 |
| 子项查找与枚举 | 分别发送带路径分量的 LOOKUP 和目录 READ 请求。resolver 在挂载锁外调用，授权进程可以直接读取本地目录记录并执行回填。成功返回后重新检查原 vnode，失效的目录返回 `ESTALE`，已经更新为另一占位状态时返回 `EAGAIN`。 |

23G90 的 `fpfs_materialize` 枚举目的目录以清除旧成员，再枚举暂存目录并通过 `renameatx_np` 搬入成员。该流程可复用 Ace 6 的同卷目录操作。UNSET 或带 `XATTR_SHOWCOMPRESSION` 的授权移除负责发布内容，失败和重试期间可保留原目录 inode 与占位状态。`fpfs_pkg_promote` 使用 FinderInfo 与包标记扩展属性。占位目录的本地子树克隆返回 `ENODATA`，避免生成不完整的副本。[目录占位与回填宿主结果](../progress/apple-services-05.md)

## 普通文件分段回填

iOS 26.6.2（23G90）`FileProvider` 的 `__materialize_partial`（`0x1acb58248`）检查临时源的逻辑 EOF 等于源区间终点，然后在目的文件上依次打洞、导入区间并查询第一个洞。首洞到达逻辑 EOF 时，`fpfs_materialize` 可以进入清除占位的路径。原厂 APFS 的 `handle_share_range`（`0xfffffe000a4f3ae0`）要求目标范围空闲，两端均到 EOF 时允许最后一个区间带非整块长度。原厂对占位目标还检查 VM 页的对齐粒度。[XNU 12377.121.6 的 fcntl 入口](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/kern/kern_descrip.c) · [XNU 12377.121.6 的 seek 入口](https://github.com/apple-oss-distributions/xnu/blob/xnu-12377.121.6/bsd/vfs/vfs_syscalls.c)

| 接口 | Ace 6 可写 APFS 行为 |
| --- | --- |
| `F_PUNCHHOLE`（`99`） | 处理 File Provider 使用的零标志 `fpunchhole_t`。移除占位文件对应区间的本地块，保留区间两侧、逻辑大小和占位标志。重复打洞保留同一覆盖结果。 |
| `SHARE_RANGE`（`0x80204a4c`） | 32 字节请求包含源 fd、填充、源偏移、目标偏移和长度。要求同卷的两个不同普通文件、可读源 fd、目标写权限，以及 `com.apple.private.apfs.share-range` 与 `com.apple.private.vfs.dataless-manipulation`。两端起点按 APFS 块校验，占位目标起点还须对齐到 VM 页。短尾段须同时到达源 EOF 和目标逻辑 EOF。 |
| `SEEK_HOLE`／`SEEK_DATA` | 占位文件按逻辑 EOF 查询本地覆盖。尚未回填的字节作为洞。存在后续本地数据时 `SEEK_DATA` 返回其偏移。完整覆盖时，`SEEK_HOLE` 从文件内返回逻辑 EOF。普通文件按实际数据流查询。 |
| UNSET | 进入分段模式后，只有已覆盖整个逻辑文件才可清除占位。回填进程也可显式截断至零，重新走全量回填。 |

导入前同步源页面，Ace 6 为目标分配独占块，源文件保留原 extent。源稀疏区间写入已分配的零块，保证已下载的零值与缺失区间在重开后仍能区分。代价是零块占用目标空间，导入需要实际读写数据。私有扩展属性 `com.hakios.fpfs.partial` 区分分段模式与全量暂存，并和本地流、物理引用及目录统计一起提交。打洞成功、导入失败时，打洞区间仍视为待回填。后续请求可重试，inode 继续保持占位。

23G90 `FileProvider` 的 `___fpfs_get_materialization_alignment_block_invoke` 取文件系统块大小与 VM 页大小的较大值。Ace 6 的分段读取用直接 I/O 和中转缓冲区，按 APFS 块识别首个缺失区间后，将 XNU resolver 请求向两端对齐到该粒度，并截到逻辑 EOF。resolver 返回后重新检查实际覆盖。相同操作与区间的并发请求可共用结果，重复出现同一起点和长度的缺口时结束当前读取。写入和 mmap 沿用全量路径。请求权限、并发与 UBC 行为待真机验证。[分段回填宿主结果](../progress/apple-services-06.md) · [对齐与回归](../progress/apple-services-09.md)

## 普通文件可清理状态与本地空间回收

23G90 的 `_fpfs_set_evictable` 先经 `_fpfs_fsetxattr` 写入 `com.apple.decmpfs`，随后用 24 字节请求标记文件。原厂短请求的第二个字是同步根 inode。标记置位后文件仍有本地数据，读取使用现有数据流。`_fpfs_evict` 刷新普通文件的准备载荷，再以全零的 32 字节请求调用单文件回收，读取返回缓冲区 `0x18` 的释放字节数。

| 接口 | Ace 6 可写 APFS 行为 |
| --- | --- |
| `MARK_PURGEABLE`（`0xc0084a44`） | 零值清除普通文件标记，支持基础非逐出标记。保留 PosterBoard 目录存储使用的旧版兼容入口。 |
| 短标记（`0xc0184a4f`） | 支持普通文件的 File Provider 标记及紧迫度更新。转换为占位的标记要求有效的普通文件准备头，逻辑大小必须等于当前数据流大小。显式同步根必须与当前路径一致。 |
| 标志和逐文件信息（`0x40084a47`、`0x40304a6d`） | 返回支持的标志位、记账 UID 和同步根。未显式指定 UID 时采用 inode 所有者。已生效的标记也通过 `EF_IS_PURGEABLE` 报告。 |
| 扩展标志（`0x40104a7b`） | 以 23G90 的位位置返回已设置的紧迫度。沿用 `com.apple.apfs.spec_telemetry` 权限检查。 |
| `PURGE_SINGLE_FILE`（`0xc0204a5f`） | 接受普通文件逐出的全零请求。释放独占数据 extent，保留 inode 和完整占位载荷，返回实际移除的已分配字节数。再次逐出已有占位的文件返回 0 字节，保留正在回填的数据。 |

标记使用文件系统自用扩展属性 `com.hakios.fpfs.purgeable`，以免与原厂 purgeable 索引混用。`_fpfs_evict` 可以从准备头直接进入显式逐出。如果已有标记，逐出还校验同步根与生效时间。活跃的原厂记录、共享 extent、硬链接、资源分支、不可变或仅追加文件均拒绝转换。普通内容修改会撤销标记和准备头。mmap 检查会撤销准备状态，经该检查的 vnode 在回收前拒绝逐出，以覆盖映射真正建立前的窗口。准备头与显式回收沿用 dataless-manipulation entitlement，并检查目标写权限。标记和回收还检查所有者或 root。

回收在挂载锁外同步和失效 UBC 页面，随后重新校验 inode 和数据状态，并清除块映射缓存。数据流、物理引用、占位状态及目录统计在同一 APFS 事务更新。返回的字节对应已解除引用的数据块，空洞不计入。旧检查点仍引用的块进入空闲队列，经过检查点保留期后可再次分配。极低剩余空间下仍需满足当前写入器的事务元数据保留要求。占位文件沿用全量和分段回填入口。[本地回收宿主结果](../progress/apple-services-07.md)

## 延迟标记、空间查询与包目录逐出

红魔参考的 HFS+ 兼容层给出了命令编号。相关查询在该实现中返回零，成员撤销是成功空操作。Ace 6 按 23G90 的 `FileProvider` 调用点和 APFS handler 接入可写 Data 卷。[参考实现](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/3eb1d04/patches/xnu-12377/added/bsd/hfs/hfs_readwrite.c#L3380)

| 接口 | 23G90 请求与 Ace 6 行为 |
| --- | --- |
| 延迟标记（`0xc0304a6f`） | `_fpfs_set_purgeable_non_evictable` 发送 48 字节请求，第三个字为 `0x80000`，起始时间位于 `0x20`，采用实时时钟的纳秒值。到期后计入可清理字节。扩展记录保存起始时间，兼容既有 16 字节即时标记，允许用原入口取消。 |
| 卷级统计（`0xc0e84a70`） | 232 字节。File Provider 使用选项 `4`，按 `0x200`、`0x400`、`0x800`、`0x8000` 分类。`0x18` 和 `0x80` 分别是计数数组和已分配字节数组的起点，各数组的第 0 项为总数。Ace 6 按调用者 UID 和标记类别过滤本卷文件，自用索引为空时总计为零。 |
| 路径字节查询（`0xc1104a71`） | 272 字节。`_fpfs_query_purgeable_bytes` 传入级别 `3`、操作 `0`、选项 `1`，从 `0x50` 读取字节数。对普通文件查询自身标记，对目录枚举其子树。统计计入已生效标记的实际分配字节，跳过空洞、孤儿和失效标记。 |
| 成员忙检查（`0xc0084a5e`） | `_fpfs_evict` 先设置目录占位，然后用参数 `1` 检查直属成员。按 23G90 调用约定返回首个忙成员的 inode，由 File Provider 转成 `EBUSY`。通过检查后，File Provider 自行用 `_fpfs_femptydir` 清空成员，复用文件删除、孤儿回收与目录统计。 |

卷级统计扫描 Ace 6 的文件系统自用标记，目录查询只遍历请求的子树。查询使用目录访问权限，成员检查和撤销须有 dataless-manipulation entitlement 和目录写权限。23G90 的同一命令还接受参数 `0`，在占位目录范围撤销已有的直属成员 vnode。Ace 6 按目录游标读取本地成员，持有引用并校验 vnode ID，复核目录占位代数与名称对应的 inode，随后在挂载锁外执行 `vn_revoke`。设备 vnode 会返回 `ENOTSUP`，因为 XNU 的设备别名撤销可能影响其他卷。 [逐出与空间统计宿主结果](../progress/apple-services-08.md) · [成员撤销回归](../progress/apple-services-09.md)

## 兼容范围与宿主复现

23G90 File Provider 的常规同步根、目录统计、占位和回填、可清理标记、单文件逐出、包目录逐出及空间查询均已有可写 APFS 入口。以本地 23G90 调用链为依据，`0xc0204a45` 的主动清理触发属于测试接口，扩展 flags 的 pristine 字段也供测试调用读取。推测下载层级设置与取消复用 `0xc1104a71`，原厂要求专用卷层级并检查 `com.apple.apfs.spec_telemetry`。这些变体和原厂后台容量清理策略属于当前兼容范围之外，Ace 6 的统计和点名逐出基于自用标记。

宿主入口 `hackios-xnu-kernel/common/tools/apfs/run-fpfs-tests.py` 用 Clang 或 GCC 编译同一套 APFS 事务代码，在独立的空 Data 镜像上运行。每套覆盖 12 个场景，保留的逐出、分段回填和目录占位镜像也从磁盘重读。独立 `apfsck` 在保留包占位上报告 `Inline compressed file: size is too big.`。该版本将 `decmpfs` 头的整个 64 位值作为解压大小，FPFS 包头使用高 24 位保存子项数。随回归运行的只读解析器核对了两种目录占位头、inode flags、无数据流及已发布包的子项。该检查覆盖字段和目录结构，独立的全卷检查结果仍单列。 [宿主验证与复现命令](../progress/apple-services-09.md) · [独立检查器的 decmpfs 解析](https://github.com/linux-apfs/apfsprogs/blob/1bd1c1c2140d13d1b6d2e03379316572bee70aa3/apfsck/xattr.c#L81)

## File Provider 真机验收项

| 能力 | 后续需要确认 |
| --- | --- |
| 分段回填真机验证 | 核对 File Provider 实际的区间对齐、权限和正式发布，覆盖并发读取、失败重试与全量回填切换。 |
| 目录回填真机验证 | 核对包目录子项计数、枚举与文件搬入的真实调用顺序，覆盖 resolver 重入、并发和中断重试。 |
| 延迟标记、分类查询与包目录逐出 | 核对真实调用者的权限、标记类别和生效边界。验证忙成员反馈、vnode 撤销时打开句柄的结果，以及清空、重试与再次下载的卷上状态。 |
| 单文件回收真机验证 | 核对 File Provider 的实际权限、UBC 失效、打开文件的并发行为，以及逐出后的 resolver 重新下载。 |

File Provider 注册域、占位文件回填和 iCloud Drive 端到端同步需另行验证。 [同步根宿主结果](../progress/apple-services-02.md) · [目录统计宿主结果](../progress/apple-services-03.md)
