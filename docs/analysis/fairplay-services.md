# 脱离 Mac 的 FairPlay 身份服务与 App Store 解密链路

目标设备为 PLQ110 上的 iOS 26.6.2（23G90）。本专题把参考项目在机内提供 Anisette、NAC、APNs、IDS validation 和 FairPlay 凭据的设计，延伸到 App Store 下载与应用启动。设备仍需联网访问 Apple 服务，不需要电脑端中继或 Intel macOS 虚拟机的 4-HWBP 手工授权。

## 1. 固定参考实现

参考仓库固定为 [GIT-LINCC/nx789j-hakios-ios26](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/f8cc66343be075d99d8eba204110374ce1972001) 的 `f8cc66343be075d99d8eba204110374ce1972001`。本节依据该提交源码和文档，不代表 Ace 6 真机结果。

身份材料由两个守护进程提供。

- `redwood_anisetted` 在 `127.0.0.1:6969` 提供软件 ADI、Anisette、GSA 元数据和 FairPlay 机器授权。ADI 核心来自 MIT 许可的 `apple-auth v0.1.6`，密码学由 MbedTLS 提供。
- `redwood_nacd` 在 `127.0.0.1:19836` 运行官方 macOS 恢复包内的签名函数，提供 NAC、APNs 证书签发和 IDS validation。签名材料在首次使用时按范围读取并核对固定摘要，缓存位于 `/private/var/hakios_sapd/nac/`。
- `libredwood26_store.dylib` 为账户和商店进程提供本机 Anisette 地址、NAC 配置、软件 EC-P256 与 IDS validation 桥接。参考提交同时包含 App Store 下载改写，但此前 Ace 6 套件只把此库注入账户和 IDS 进程。

Anisette 地址文件是两个 root 守护进程和 mobile 账号进程之间的启用开关。参考实现以 `0644 root:wheel` 写入 `/private/var/hakios_sapd/anisette_url.txt`，状态目录为 `0755`。只把文件设为 root 私有会使 `akd`、`accountsd`、`appleaccountd` 和 `identityservicesd` 中的注入库读取失败，从而误走不存在的硬件 ADI 路径。NAC 配置文件同样需要让 mobile 进程读取，其私有签名材料继续留在仅 root 可访问的 `nac` 子目录。

参考 App Store 下载与解密链路分为五段。

1. `appstored` 的下载任务在确认本机 Anisette 可用后，以同一账号和 GUID 再请求不含 `dpInfo` 的 Variant B IPA，并更新安装资产的元数据。
2. 改写后的 SINF 不能依赖原厂 SQLite 保存，参考实现使用进程内 LRU、`/private/var/tmp/rw_sinf_<itemId>.bin` 回退和安装任务注入三种交接方式。
3. `appstored` 使用下载响应中的 DSID、`X-Token` 和商店数据调用本机 `/v1/fairplay/auto_enroll`。服务完成机器授权后把 FairPlay 凭据写入 `/private/var/hakios/fairplay/`。
4. `installd` 的 `MIInstallableBundle finalizeInstallationWithError:` 完成后调用 `/v1/fairplay/decrypt`。监督进程也可以由 `.rw_fpdec_req_<pid>_<seq>` 请求唤醒，并执行 `redwood_fpdec --bundle <App.app> --json`。
5. `redwood_fpdec` 优先把工作密钥和 SUPF 页记录注册到 `/dev/hakios_fp`。内核在缺页时按 4 KB 页解密，磁盘继续保留原厂 `cryptid=1` 密文、CMS、CodeDirectory、Team ID 和 entitlements。参考设备没有该设备节点时，会离线解密并用 `/var/jb/usr/bin/ldid` 重签。

参考项目的默认五级商店回退、高规格设备能力上报、完整多账号商店切换和 HFSX 专用存储兼容不属于 Ace 6 这条最小链路。

## 2. Ace 6 差异与适配决定

可写 Data 卷在 Ace 6 上是原生 APFS。参考设备因 HFSX 把 staging mode 2 改成复制，并安装强制 `performAPFSClone` 返回失败的 hook。Ace 6 不继承这两项降级。构建副本保留调用方的 staging mode 和 clone 请求，不安装该 hook，让原厂方法保持原样，并带 `ace6-native-apfs-preserve-clones` 结构标记。

Ace 6 没有参考设备上的 `/var/jb/usr/bin/ldid`。应用安装后的主要路径必须依赖内核页解密，不能把离线重签当作可用回退。`redwood_fpdec` 仍按参考源码构建，但 `redwood_anisetted` 默认查找 `/fairplay/bin/fairplay/redwood_fpdec`，与 Ace 6 套件运行时路径一致。

此前 Ace 6 只有 `redwood_anisetted`、`redwood_nacd` 和 `libredwood26_store.dylib`。身份库没有注入商店或安装进程，内核也没有 `/dev/hakios_fp`、FairPlay 页回调和 `apple_protect` 失败返回修正。本轮同时补齐用户态产物、注入范围、内核注册表、缺失页解密和打包规则。

当前配置为第 3 版 `identity-apns-ids-appstore`。第 1 版 `identity-apns` 和第 2 版 `identity-apns-ids` 继续可加载、安装和严格回读。

## 3. 套件与注入范围

当前套件有五个角色。

| 角色 | 文件 | 架构与类型 | 作用 |
| --- | --- | --- | --- |
| Anisette | `redwood_anisetted` | arm64e、可执行文件 | ADI、Anisette、GSA、FairPlay 自动授权和本机解码器调用 |
| NAC/APNs/IDS | `redwood_nacd` | 非 PAC arm64、可执行文件 | NAC、APNs 证书签发、IDS validation |
| 商店身份库 | `libredwood26_store.dylib` | arm64e、动态库 | 账户兼容、IDS 桥接、App Store 下载改写和自动凭据申请 |
| 内核解码注册器 | `redwood_fpdec` | arm64e、可执行文件 | 读取凭据、检查应用、注册内核页解密 |
| 安装注入库 | `libredwood26_fp.dylib` | arm64e、动态库 | 安装校验兼容与安装完成后唤醒解码器 |

商店身份库注入以下进程。

```text
/fairplay/lib/fairplay/libredwood26_store.dylib accountsd akd appleaccountd Preferences identityservicesd AppStore appstored amsaccountsd amsengagementd storekitd itunesstored jetpackassetd
```

安装注入库只进入 `installd`。

```text
/fairplay/lib/fairplay/libredwood26_fp.dylib installd
```

加载器检查每项的架构、PAC ABI、Mach-O 类型、签名 SuperBlob、CodeDirectory、动态依赖和行为标记。动态依赖只允许公共系统路径。安装库继续保留参考实现 `validateSinfWithError:` 对 FairPlay 120 和 174 错误的兼容放行。原生 APFS 下是否仍需要这一放行只能上机确认。

第 3 版可以从本套件第 1 或第 2 版注入行升级。若旧行出现当前才有的安装库目标，或当前配置回退到旧版本，加载器把它视为冲突。自定义目标、重复管理行和缺少安装目标都会在写入前拒绝。

`fairplay_services.py` 还保留三个消息守护进程的 Jetsam 下限。启动缓存中的 `identityservicesd`、`imagent` 和 `imcore.imtransferagent` 分别采用 96/72、80/64 和 64/48 的 ActiveSoft/InactiveHard 限值，其他字段保持原值。

## 4. 本机交叉编译

可复现入口为 `devices/ace6/build-fairplay-reference.sh`。脚本核对参考提交，准备或复用以下固定依赖，在构建目录生成适配副本，再把五个产物和 `suite.json` 写入输出目录。

| 输入 | 固定版本 | 用途 |
| --- | --- | --- |
| `xybp888/iOS-SDKs` 的 `iPhoneOS26.5.sdk` | `e006ed40fc54e646622695c057bf430cc4babd57` | 头文件与 TAPI `.tbd` |
| Unicorn | `d568885d64c89db5b9a722f0c1bef05aa92f84ca` | arm64 NAC 执行器 |
| WindySha/iOSStore | `9883225cbacb7af257477d009eaa2ef1dda2abba` | arm64 NAC 静态子集 |
| apple-auth | `e8d4002c6eb51944d5aa05b0f45d035205939e0b` | arm64e ADI 核心 |
| MbedTLS | `107ea89daaefb9867ea9121002fbbdf926780e98` | arm64e 密码学静态库 |
| Procursus ldid | `v2.1.5-procursus8` | 本机 ad-hoc 签名 |

宿主 Apple ld64 956 不能读取 SDK 的 `.tbd`，LLD 23 又会把 arm64e 输出降为普通 arm64。脚本用 LLD 23 生成带真实 iOS install name 的系统库桩，把 arm64e 桩的 CPU subtype 设为 `0x80000002`，再由 Apple ld64 完成最终链接和 PAC 输出。最终 Mach-O 不记录宿主桩路径。

脚本对参考源码的替换都要求精确命中一次。Anisette 副本只修改解码器默认路径。安装库副本保留 staging mode 和 clone 参数，并跳过参考实现安装 `performAPFSClone` 兼容 hook 的代码，让原厂方法保持原样。参考检出目录保持干净。

## 5. 内核页解密

Ace 6 的内核入口在 `xnu26/files/bsd/dev/ace6/ace6_fairplay.c`。核心从参考项目 MIT 许可实现移植并按 UAPI、整数密码学、注册表支持和注册操作拆成四个头文件，避免大型单文件。内部符号使用 Ace 6 前缀，字符设备路径和用户态 ioctl 数值保持兼容。

控制设备 `/dev/hakios_fp` 为 `0600 root:wheel`，打开和写操作还检查 root。注册请求固定 96 字节，注销请求 32 字节，统计请求 80 字节，每页记录 32 字节。实现保留以下约束。

- 最多 512 个切片，页记录总预算 64 MiB。
- 重复注册相同内容保留原 generation 和 handle。
- 文件系统标识、inode、文件大小、CPU 类型和 subtype 用于防止 inode 复用和错误切片匹配。
- 注册、替换、注销和刷出在控制路径处理密钥清零。热路径只复制 224 字节快照，锁外执行 AES-128、MD5、SHA 和页解密。
- `text_crypter_create` 只处理 `com.apple.unfree`。驱动通过路径、文件系统标识、文件号、大小和 CPU 属性查注册表，未注册映像继续拒绝。
- boot 参数 `ace6_fp_pager=0` 保留设备但禁用 `text_crypter_create` 挂接。

驱动由 `hakios_drivers_init()` 启动。完整目标是 arm64e 的 XNU 26.6.2 单元构建，因此在 `direct-metal.json` 增加驱动，并加入对 `vm_apple_protect.c` 的替换单元。

该原厂文件在仓库内完整保留 1529 行。构建层只能按翻译单元替换，不能对缓存源码应用行级补丁，所以这里使用完整 overlay。相对 26.6.2 原文件只有一项行为变化。`vm_apple_protect_pager_data_request()` 收到 `KERN_MEMORY_ERROR` 时继续返回它，其他错误仍返回 `KERN_ABORTED`。把终端解密失败改成可重试错误会造成缺页循环。

## 6. 宿主结果

- `build-fairplay-reference.sh` 从固定参考提交生成五个 arm64/arm64e 产物，均通过结构检查和 ldid 签名。`redwood_fpdec` 只依赖 libSystem 与 libcommonCrypto，安装库只依赖 libSystem 与 libobjc，二者没有 PrivateFrameworks 依赖。
- `test-fairplay-services.py` 在 Windows Python 3.11 和 WSL Python 3.12 通过。覆盖五角色清单、签名与标记、缺少角色、旧版三角色清单、两条注入、保护作业、第 1 版和第 2 版升级到第 3 版、第 3 版降级拒绝、重复行、错误安装目标、原子写入和篡改回读。
- `test-ace6-fairplay-core.py` 在 Clang、Clang 20 和 GCC 的 ASan/UBSan 下通过。覆盖 NIST AES-128 ECB/CBC、MD5、SHA-1、SHA-256、固定 FairPlay 页密钥向量、4 KB 原位与非原位解密、幂等注册、替换 generation、文件大小匹配、越界、释放前密钥清零和统计回收。
- Direct Metal 完整构建生成 `mach.development.bcm2837`，报告 `compiled 109 of 109`。最终内核包含 `_ace6_fairplay_init`、`_ace6_fp_text_crypter_create`、`/dev/hakios_fp` 和 `hw.ace6_fp_stats`。`vm_apple_protect.c` 的差异核对只有上述错误返回处理。
- 新 XNUP 为 40236040 字节，SHA-256 为 `387e5e31a0b3a7624ec769606a79647f9ab8d9aa43e90d31e6359a043f2a9ac9`。真实 23G90/System03 启动缓存接入后，第 3 版五个角色和两条注入通过严格 APFS 回读，独立 `apfsck -c` 返回成功。
- 当前代码重新审计第 3 版新 XNUP，报告 `verified=true`、`identity-apns-ids-appstore`、五个角色和三个受保护作业。上一轮第 2 版 XNUP 仍报告 `verified=true` 和 `identity-apns-ids`，其三角色清单继续受支持。

## 7. 待真机验证

宿主回归没有运行 iOS 守护进程，也没有请求 Apple 服务。以下结论仍需 Ace 6 上机确认。

- App Store 登录、Variant B IPA 请求、资产元数据更新、LRU 与磁盘 SINF 交接，以及安装任务最终取得的 SINF 是否被原厂验证接受。
- `appstored` 是否在正确时机取得 DSID、`X-Token` 与商店响应，自动授权端点是否生成与下载账号匹配的 FairPlay 凭据，多账号切换如何选择凭据。
- `installd` 的 finalize 钩子、监督进程请求文件、HTTP 解密请求和重复安装时序。安装库保留的 120/174 兼容放行在 Ace 6 原生 APFS 上的必要性未验证。
- `/dev/hakios_fp` 的运行时创建、root 权限、ioctl、密钥导入、缺页缺页回调、错误返回和跨重启重新注册。内核构建通过不等同于驱动已在目标硬件上执行。
- `cryptid=1` 应用、框架和插件能否在保持原厂 CMS、CodeDirectory、Team ID 与 entitlements 的情况下启动。Ace 6 没有离线重签回退，上述任一步失败都会阻断这条应用运行路径。
- 原生 APFS clone 保留后的安装结果、空间行为，以及商店目标注入对 `AppStore`、`appstored`、`amsaccountsd`、`amsengagementd`、`storekitd`、`itunesstored` 和 `jetpackassetd` 的实际影响。

因此本轮完成的是参考链的 Ace 6 用户态打包、内核能力、完整构建和宿主回归，不能表述为 App Store 下载或应用解密已真机完成。
