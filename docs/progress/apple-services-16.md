# Apple 服务 16 · 账户、商店、iCloud 与 APNs 联合宿主回归

本轮在同一份 PLQ110、iOS 26.6.2（23G90）System03 和当前内核产物上联合验证 Apple ID、App Store 下载与应用解密、iCloud、APNs、FairPlay 与 FPFS 的集成关系。工作留在独立 `apple-services` 分支，没有修改原 `dev` 工作目录，没有连接设备或执行上机测试。本轮新增联合回归脚本，复用已完成的原生服务、FairPlay、FPFS 适配与构建产物。

## 输入

- 当前五角色 FairPlay 套件为第 3 版 `identity-apns-ids-appstore`，来自 `.local/apple-services-15/compiled/suite.json`。
- 当前可打包 XNUP 为 40236040 字节，SHA-256 为 `387e5e31a0b3a7624ec769606a79647f9ab8d9aa43e90d31e6359a043f2a9ac9`。
- 打包入 XNUP 的 arm64e 内核 SHA-256 为 `740e522dc1e77893a438b2a823fd332cf954d972a58614f7b090c7ac91ca6033`。
- System03 使用前序 FPFS 和 FairPlay 回归采用的真实 23G90 卷；原厂 rootfs 来自 `hakios26-23g90/rootfs`。

## 联合检查

`devices/ace6/test-apple-services-joint.py` 对 XNUP 执行强制严格审计，要求同时选择 `account apns clock drive icloud store` 六组、采用当前内核并保留有效系统镜像、启动参数和入口摘要。随后脚本从同一 System03 临时生成原厂控制、仅叠加六组原生服务、再叠加当前 FairPlay 套件三份启动缓存，并检查以下关系。

- 六组原生服务配置必须保持第 2 版，账户和商店合计十个原生依赖及六个 bundle，APNs 保持六个原生依赖。
- 所有选中服务的可执行文件、辅助作业和 Mach 注册必须通过审计；System03 原本存在的作业还必须继续存在。
- 联合缓存必须与最终 XNUP 内的 `xpc/launchd.plist` 逐字节一致，SHA-256 为 `b9f912af43f7ef9b85a62763398838e4d187df9678a5816fef2deca52d943d09`。
- 原生服务层只能改动六组管理的作业。FairPlay 层只能新增 `com.hakios.fairplay.anisette` 和 `com.hakios.fairplay.nac`，并且只能修改 `com.apple.identityservicesd`、`com.apple.imagent`、`com.apple.imcore.imtransferagent` 三个受保护原厂作业。
- 联合作业层不得写入运行文件。FairPlay 层只能写入五个产物、`enable` 和 `etc/inject.conf`。
- 商店库必须覆盖 `amsaccountsd`、`appstored`、`itunesstored`、`jetpackassetd`、`storekitd`，身份库还必须覆盖账户侧的 `accountsd`、`akd`、`appleaccountd`、`Preferences`。安装库只能注入 `installd`。
- 商店和安装注入不得覆盖 `cloudd`、`ckdiscretionaryd`、`SecureBackupDaemon`、`cloudphotod`、`syncdefaultsd`、`FileProvider`、`bird` 或 `apsd`。
- 五个 FairPlay 产物必须保留自动凭据与解码入口、Variant B IPA 下载和 SINF 交接标记，以及 NAC、APNs 身份和 IDS validation 标记。

脚本还直接解析最终 arm64 Mach-O 符号表，要求同一内核同时包含 `_ace6_fairplay_init`、`_ace6_fp_text_crypter_create`、`_apfs_fs_set_dataless`、`_apfs_fs_get_dir_stats`、`_apfs_fs_punch_dataless`、`_vfs_materialize_file` 和 `_vfs_materialize_dir` 七项符号。此检查读取最终内核文件，不依赖源码声明或构建日志。

## 回归结果

完整命令在 WSL `UniXNU-Ace6` 中通过，日志保存在忽略目录 `.local/apple-services-16/joint-regression.log`。结果为六个服务组、原生配置第 2 版、FairPlay 第 3 版五产物、十个账户/商店原生依赖、六个 bundle、六个 APNs 依赖、七个联合内核符号和三项受保护原厂作业。

五项负向控制也在同一真实卷上按预期拒绝：

1. 将 `com.apple.cloudd` 的 `RunAtLoad` 改为关闭后，严格作业审计失败。
2. 清空 `com.apple.apsd` 的 Mach 注册后，严格作业审计失败。
3. 将 `com.apple.amsaccountsd` 的 `RunAtLoad` 改为关闭后，严格作业审计失败。
4. 将 FairPlay Anisette 作业的 `RunAtLoad` 改为关闭后，FairPlay 回读校验失败。
5. 从联合注入行删除 `identityservicesd` 后，注入冲突检查失败。

脚本通过 Python `py_compile`。本轮没有修改生产运行代码或重新生成服务二进制，联合回归验证的是当前已构建并打包的同一组产物及其相互关系。

## 未验证范围

本次是静态包约束、真实系统配置生成、产物标记和最终内核链接结果的宿主联合回归。它没有启动 iOS 进程，也没有请求 Apple 服务。

Apple ID 登录和账户状态迁移、App Store 实际下载 Variant B IPA、SINF 改写与安装交接、自动 FairPlay 凭据申请和按页解密、iCloud 账户与备份及同步、File Provider 运行态回填和 FPFS 本地回收、APNs 证书签发与续签、实网重连和推送收发，以及内核 `/dev/hakios_fp` 和 FPFS 驱动在 Ace 6 硬件上的运行行为仍待上机验证。

## 复现

联合脚本需要传入真实 23G90 rootfs、System03、当前套件、最终 XNUP 和对应内核：

```powershell
wsl -d UniXNU-Ace6 -- python3 /mnt/d/workspace/hakios-ace6/worktrees/apple-services/hackios-xnu-kernel/devices/ace6/test-apple-services-joint.py `
  --original /root/hakios26-23g90/rootfs `
  --system /mnt/d/workspace/hakios-ace6/hakios/ios26-work/ace6-23g90-resident/desktop-expanded-direct-metal-ufs-system-03/system-23g90.apfs `
  --suite /mnt/d/workspace/hakios-ace6/worktrees/apple-services/.local/apple-services-15/compiled/suite.json `
  --payload /mnt/d/workspace/hakios-ace6/worktrees/apple-services/.local/apple-services-15/payload/ace6-23g90.xnup `
  --kernel /mnt/d/workspace/hakios-ace6/worktrees/apple-services/.local/apple-services-15/kernel/mach.development.bcm2837
```
