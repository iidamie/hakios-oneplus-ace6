# Apple 服务 15 · App Store 下载与应用解密适配

目标为 PLQ110、iOS 26.6.2（23G90）和 System03。本轮在独立 `apple-services` 分支移植参考提交 `f8cc66343be075d99d8eba204110374ce1972001` 的 App Store 下载改写、FairPlay 自动授权、安装后解码请求和内核按页解密能力。没有修改原 `dev` 工作目录，没有连接设备或执行上机测试。

## 参考与 Ace 6 差异

参考链路由商店注入库改写 `appstored` 的下载任务，使用进程内 LRU、`/private/var/tmp/rw_sinf_<itemId>.bin` 和安装任务注入交接 SINF。下载进程向本机 Anisette 服务申请 FairPlay 凭据，安装进程在 `finalizeInstallationWithError:` 后调用解码服务。`redwood_fpdec` 优先把工作密钥和 SUPF 页记录注册到 `/dev/hakios_fp`，缺页时由内核透明解密，原厂密文和签名留在磁盘。参考机的离线重签回退依赖 `/var/jb/usr/bin/ldid`，Ace 6 不采用该回退。

Ace 6 的可写 Data 是原生 APFS。参考设备为 HFSX 强制关闭 clone 并把 staging mode 2 改为复制，Ace 6 保留原请求和 `performAPFSClone` 原实现。安装校验仍保留参考实现 `validateSinfWithError:` 对 FairPlay 120/174 错误的兼容放行，它在 Ace 6 上是否仍需要只能上机确认。

## 用户态与配置

- FairPlay 清单升级到第 3 版 `identity-apns-ids-appstore`，共五个角色。新增 `redwood_fpdec` 和 `libredwood26_fp.dylib`，并扩展 `redwood_anisetted` 对 Ace 6 解码器路径的调用。
- 商店身份库注入 `accountsd`、`akd`、`appleaccountd`、`Preferences`、`identityservicesd`、`AppStore`、`appstored`、`amsaccountsd`、`amsengagementd`、`storekitd`、`itunesstored` 和 `jetpackassetd`。安装库只注入 `installd`。
- 第 3 版可以从本套件第 1 版或第 2 版注入行升级。降级到旧版、自定义冲突、重复管理行、缺少安装目标或出现当前版本才有的旧行都会原子拒绝。第 1 版和第 2 版三角色清单继续可加载、安装和严格回读。
- `build-fairplay-reference.sh` 在本机构建目录生成适配副本。Anisette 仅改默认解码器路径。安装库保留 staging mode 和 clone 参数，跳过参考实现安装 `performAPFSClone` 兼容 hook 的代码，让原厂方法保持原样。所有文本替换要求命中固定次数，参考检出保持干净。
- 脚本在同一固定依赖缓存上实际构建并签名五个产物。工具大小分别为 Anisette 985808 字节、NAC 3207168 字节、商店库 477760 字节、解码器 91344 字节和安装库 72000 字节。

## 内核

- 新增 `xnu26/files/bsd/dev/ace6/ace6_fairplay.c` 和从 MIT 许可参考核心移植的四个职责头文件。内部符号使用 Ace 6 前缀，`/dev/hakios_fp` 路径、96/32/80 字节 ioctl 请求和 32 字节页记录保持兼容。
- 控制设备为 `0600 root:wheel` 并要求 root。注册表限制为 512 个切片和 64 MiB 页记录。注册表实现支持幂等重注册、替换 generation、文件大小和 CPU 属性匹配、注销、刷出及密钥清零。热路径复制 224 字节快照后在锁外解密 4 KB 页。
- `hakios_drivers_init()` 在 `/dev` 建立后启动驱动，保留 `ace6_fp_pager=0` 禁挂接开关。`text_crypter_create` 只响应 `com.apple.unfree`，经路径和 vnode 属性查注册表，未注册映像继续拒绝。
- Direct Metal 配置加入驱动单元和 `vm_apple_protect.c` 替换单元。后者完整保留 XNU 26.6.2 原文，只把 FairPlay 回调返回的 `KERN_MEMORY_ERROR` 原样传出，其他失败仍返回 `KERN_ABORTED`。这样终端密钥或页认证失败会形成缺页错误，不会无限重试。

## 宿主回归

- `test-fairplay-services.py` 在 Windows Python 3.11 和 WSL Python 3.12 通过。覆盖五角色 ABI、签名、依赖和标记，缺少解码器或安装库，旧版三角色清单，两条注入，升级、降级拒绝、重复行、错误安装目标、保护作业、原子失败和篡改回读。
- `test-ace6-fairplay-core.py` 在 Clang、Clang 20 和 GCC 的 ASan/UBSan 下通过。覆盖 NIST AES-128 ECB/CBC、MD5、SHA-1、SHA-256、固定 FairPlay 页密钥向量、原位与非原位 4 KB 解密、幂等注册、替换后旧 handle 失效、文件大小和 subtype 匹配、越界拒绝、失败后状态保持、统计回收和释放前密钥清零。
- 真实 `suite.json` 通过当前加载器。`vm_apple_protect.c` 与 WSL 中 XNU 26.6.2 原始文件逐行比较，仅新增来源说明和一项错误返回处理。
- Direct Metal arm64e 完整构建报告 `compiled 109 of 109`。内核 SHA-256 为 `740e522dc1e77893a438b2a823fd332cf954d972a58614f7b090c7ac91ca6033`，符号表确认包含 `_ace6_fairplay_init` 和 `_ace6_fp_text_crypter_create`，字符串确认设备、统计项和挂接完成日志进入最终内核。
- 在真实 23G90/System03 启动缓存上重建辅助 APFS 与 XNUP。相对无 FairPlay 基线只新增五个角色产物、`enable` 脚本、两个 FairPlay 作业及已知的三项 Jetsam 修改。第 3 版元数据固定五角色、两条注入和三个受保护原厂作业。
- 新 XNUP 为 40236040 字节，SHA-256 为 `387e5e31a0b3a7624ec769606a79647f9ab8d9aa43e90d31e6359a043f2a9ac9`。独立 `apfsck -c` 通过。`apple_services.py --verify` 对新 XNUP 报告 `verified=true` 和 `identity-apns-ids-appstore`。
- 当前代码对上一轮第 2 版 XNUP 仍报告 `verified=true` 和 `identity-apns-ids`，确认三角色旧载荷回读未回归。旧版 XNUP 使用原有三个产物摘要，没有被重写成第 3 版角色集合。

## 未验证范围

宿主测试没有运行 iOS 进程或请求 Apple 服务。App Store 登录、Variant B IPA 请求、SINF 改写与安装任务交接、自动 FairPlay 凭据申请、账号匹配、安装完成钩子、监督进程唤醒和解码 HTTP 服务均待上机验证。

内核已完整编译链接并执行纯逻辑回归，但 `/dev/hakios_fp` 的运行时创建、root 权限、真实密钥导入、SUPF 页记录、缺页回调、错误终止和重启后自动注册仍未在 Ace 6 硬件上执行。Ace 6 没有离线 `ldid` 回退，内核注册失败会阻断原版加密应用运行。原生 APFS clone 保留、120/174 兼容放行和各商店进程注入的实际效果同样待真机确认。
