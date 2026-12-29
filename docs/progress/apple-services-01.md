# Apple 服务启动配置适配

本轮面向 Ace 6 PLQ110 和 iOS 26.6.2（23G90），以顶层 `main` 的 `98dccb9` 为基线。iCloud 相关服务沿用参考项目的按需启动思路。Ace 6 的打包脚本从本地原厂 23G90 启动缓存读取作业定义，核对 System03 中的可执行文件与 Mach 服务，再将选中的配置写入 XNUP 的辅助卷。 [NX789J 参考实现](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/3eb1d045885fee477f614d2b696e014e57d9fba2/scripts/pack/sysopt_rootfs_patch.py#L1183)

## 打包入口

使用 [Direct Metal 打包命令](../development.md)，提供 `--ufs-root` 和 `--ufs-data`。每次传入一个 `--apple-services`，可重复传入以组合多组。

| 选项 | 本轮调整 |
| --- | --- |
| `clock` | 恢复 `timed` 的原厂启动和定时触发项。 |
| `account` | 为 `akd`、`appleaccountd` 恢复通知触发项，保留 `accountsd` 的 Mach 服务。 |
| `store` | 恢复选定的通知、下载队列和安装协调触发项，保留商店及下载服务的 Mach 接口。 |
| `icloud` | 补回 `syncdefaultsd`，让 CloudKit、照片、备份相关作业按需启动。 |
| `drive` | 补回 `bird`，保留 `bird` 与 `FileProvider` 的 Mach 服务，按需启动。 |
| `apns` | 恢复 `apsd` 的原厂通知与条件保活配置。 |

## 验证结果

宿主机验证在 WSL 中使用原厂 23G90 rootfs 和现有 System03。默认缓存与基线逐字节一致。六组配置分别验证通过，组合加载选择了 20 个作业并产生 12 处作业差异。重复应用结果一致，遇到重复的 Mach 服务或可执行文件不匹配时整组拒绝。

完整 XNUP 已在宿主机打包。构建复用了稳定内核、System03 和已有板级输入，采用基础联合性能配置。包内缓存包含新增的 `bird` 与 `syncdefaultsd`，并保留所有选中作业的原厂 Mach 服务定义。

## 待验证

真机验收需依次确认冷启动时钟与联网状态、Apple ID 登录和重启后的账户状态、商店浏览与安装、iCloud 数据同步，以及 APNs 注册、收发和重连。云盘读写还需单独验证 APFS 文件系统能力。本轮记录仅覆盖宿主构建及载荷回读。
