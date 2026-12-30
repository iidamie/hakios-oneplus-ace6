# 脱离 Mac 的端侧 FairPlay 身份服务

目标设备为 PLQ110 上的 iOS 26.6.2（23G90）。适配沿用参考项目在机内提供 Anisette、NAC 和 APNs 身份材料的设计，让 Apple 服务的认证请求走本机回环，不再依赖 Intel macOS、Music 授权或电脑端中继。设备仍需联网访问 Apple 服务。

## 1. 参考实现

参考仓库固定为 [GIT-LINCC/nx789j-hakios-ios26](https://github.com/GIT-LINCC/nx789j-hakios-ios26/blob/f8cc66343be075d99d8eba204110374ce1972001) 的 `f8cc66343be075d99d8eba204110374ce1972001`。以下结论来自该提交的源码和文档，不是 Ace 6 真机结果。相较上一轮的 `3eb1d045`，当前提交在 `redwood_nacd` 中增加 `ids-validation` 和对应的初始化、缓存路径，在 `libredwood26_store.dylib` 中增加 `IDSValidationQueue`、软件 EC-P256 和 IDS 验证桥接；Anisette 工具的源代码与依赖固定点未变。

- `redwood_anisetted` 在 `127.0.0.1:6969` 提供软件 ADI、Anisette、GSA 元数据和 FairPlay 机器授权端点。ADI 核心来自 MIT 许可的 `apple-auth v0.1.6` 并保留参考仓库的兼容补丁，密码学由 MbedTLS 提供。
- `redwood_nacd` 在 `127.0.0.1:19836` 接收 NAC 签名和 framed JSON 请求。首次使用时，它从 Apple 官方恢复包按范围读取 macOS 26A434 的 `AppleAccount`，校验固定 SHA-256 后在 Unicorn ARM64 W^X 实例中运行签名函数。缓存位于 `/private/var/hakios_sapd/nac/`，空闲后释放执行实例。
- 同一 NAC 服务会用官方 26A434 `apsd` 的签名函数向 Albert 签发新的 APNs 设备证书。签发结果先经 `SecPKCS12Import` 校验，再以 `0600 mobile:mobile` 原子写入 `/private/var/hakios_sapd/apns_identity.p12` 和移动用户目录下的回退位置，随后让原厂 `apsd` 重新读取。证书进入续签窗口时再次执行同一流程。
- `libredwood26_store.dylib` 的参考实现包含多项商店与云服务钩子。本轮只将它启用到 `accountsd`、`akd`、`appleaccountd` 和 `Preferences`，供 AuthKit、Anisette 和 NAC 调用使用。参考实现中的商店下载改写、安装钩子及按页解密没有进入本轮的进程范围。
- 参考仓库没有提交 Apple 二进制或设备私钥。NAC 和 APNs 所需的官方组件在设备运行时下载并校验，ADI 与生成的 FairPlay/APNs 身份材料留在可写 Data 卷。参考工具本体遵循其 GPL-3.0-or-later 等上游许可，项目归属记录在顶层 `NOTICE`。

当前 Ace 6 套件仍使用 `identity-apns` 配置，向 `accountsd`、`akd`、`appleaccountd` 和 `Preferences` 注入身份库。当前提交新增的 IDS 代码会进入三个已构建产物并通过结构标记检查，`identityservicesd` 的注入、iMessage 和 FaceTime 服务策略尚未进入 Ace 6 套件。

## 2. Ace 6 打包接口

三个服务产物是本机编译输入，路径由 `--fairplay-suite` 指向的清单描述。`fairplay_services.py` 不从网络构建或下载工具，也不接受仓库中的二进制。清单固定参考提交，并逐项记录文件大小和 SHA-256。

```sh
python3 -B hackios-xnu-kernel/devices/ace6/fairplay_services.py \
  manifest /path/to/fairplay-build/compiled /path/to/fairplay-build/suite.json

python3 -B hackios-xnu-kernel/devices/ace6/gpu/direct-metal/package.py \
  /path/to/output --ufs-root --ufs-data /path/to/data \
  --apple-services account --apple-services store --apple-services apns \
  --fairplay-suite /path/to/fairplay-build/suite.json
```

产物目录必须是清单目录的下级或同一目录。工具写入清单前检查三个产物的结构和行为标记，之后每次打包都会重新核对摘要。未传 `--fairplay-suite` 时，辅助卷和启动缓存与以前相同。

加载器对三个角色分别执行以下检查。

| 角色 | 文件 | 架构与文件类型 | 运行时约束 |
| --- | --- | --- | --- |
| Anisette | `redwood_anisetted` | arm64e、可执行文件 | 含 `apple-auth`、回环认证、GSA 元数据与 FairPlay 机器授权标记 |
| NAC/APNs | `redwood_nacd` | 非 PAC arm64、可执行文件 | 含 NAC、Albert、APNs 路径和两个固定官方组件摘要 |
| 身份注入 | `libredwood26_store.dylib` | arm64e、动态库 | 含 23G90 Anisette、NAC 配置和 XPC 服务方法标记 |

所有 Mach-O 都必须带可解析的 code signature SuperBlob 和 CodeDirectory。动态依赖只允许 `/System/Library` 和 `/usr/lib` 下的公开组件，并拒绝 `PrivateFrameworks`、设备本地路径及不安全的 rpath。这项结构检查不替代设备的 AMFI 校验。清单、文件、产物路径和链接检查通过后，打包器才修改辅助卷和 launchd 缓存。

## 3. 本机交叉编译

可复现入口为 `hackios-xnu-kernel/devices/ace6/build-fairplay-reference.sh`。脚本接受参考仓库、被忽略的构建目录和输出目录，核对参考提交为 `f8cc66343be075d99d8eba204110374ce1972001`，随后准备或复用以下固定依赖并构建三个工具。

| 输入 | 固定版本 | 用途 |
| --- | --- | --- |
| `xybp888/iOS-SDKs` 的 `iPhoneOS26.5.sdk` | `e006ed40fc54e646622695c057bf430cc4babd57` | 头文件与 TAPI `.tbd` |
| Unicorn | `d568885d64c89db5b9a722f0c1bef05aa92f84ca` | arm64 NAC 执行器 |
| WindySha/iOSStore | `9883225cbacb7af257477d009eaa2ef1dda2abba` | arm64 NAC 静态子集 |
| apple-auth | `e8d4002c6eb51944d05b0f45d035205939e0b` | arm64e ADI 核心 |
| MbedTLS | `107ea89daaefb9867ea9121002fbbdf926780e98` | arm64e 密码学静态库 |
| Procursus ldid | `v2.1.5-procursus8` | 本机 ad-hoc 签名 |

宿主工具链与参考仓库的理想环境存在三处实际差异，脚本按当前固定源码处理。

- MbedTLS v3.6.2 在 Clang 24 上触发新增的 `-Wunterminated-string-initialization`，项目自身又启用 `-Werror`。arm64e MbedTLS 与 apple-auth 用 Clang 20 构建，保留上游告警策略。apple-auth 的参考补丁保留 CRLF，脚本仅在临时补丁副本中去掉 CR 后应用到固定 LF 文本。
- 固定 Unicorn 源码实际写作 `PROT_WRITE | PROT_READ | PROT_EXEC`，参考脚本查找了相反的操作数顺序。脚本删除初始映射的执行位，保留源码已有的后续 `mprotect` 转换。Unicorn 固定版本的静态目标是 `bundling_target`。
- 宿主 Apple ld64 956 不能读取 SDK 的 `.tbd`，LLD 23 又会把 `arm64e` 输出降为普通 `arm64`。脚本用 LLD 23 生成带真实 iOS install name 的最小系统库桩，把 arm64e 桩的 CPU subtype 设为 `0x80000002`，再由 Apple ld64 完成最终链接和 PAC 输出；最终 Mach-O 不记录宿主桩路径。

脚本验证三个工具并为产物目录生成 `suite.json`。本轮在同一固定依赖缓存上再次运行脚本，重产物的 SHA-256 与首次构建一致。

## 4. 启动与数据流

辅助卷中安装以下运行文件。

- `/hakios/bin/fairplay/redwood_anisetted`
- `/hakios/bin/fairplay/redwood_nacd`
- `/hakios/bin/fairplay/enable`
- `/hakios/lib/fairplay/libredwood26_store.dylib`

两个守护进程由 `com.hakios.fairplay.anisette` 和 `com.hakios.fairplay.nac` 启动。作业以 root 运行，设置 `EnablePressuredExit=false` 和内存上限，并使用参考服务的 `PathState` 保活。两个作业以 `RunAtLoad` 启动，先经 `enable` 创建状态目录和回环地址文件，再 `exec` 原服务进程。这样首次启动不依赖预先存在的 `/private/var/hakios_sapd`，后续启动也能直接看到持久化状态。

`enable` 每次把 `/private/var/hakios_sapd/anisette_url.txt` 原子设置为 `http://127.0.0.1:6969`，权限为 `0600`。它先拒绝状态目录或地址文件为符号链接、目录等非普通文件的情况，临时文件使用当前 PID 后再替换普通地址文件。该文件是本套件的显式选择开关，因此已有外部中继地址会被本地地址替换，异常链接会在修改前停止服务启动。

`/hakios/etc/inject.conf` 只增加一条身份注入：

```text
/hakios/lib/fairplay/libredwood26_store.dylib accountsd akd appleaccountd Preferences
```

注入范围与反射出的 Mach 作业都没有 `appstored`、`AppStore`、`installd` 或 `apsd`。NAC 服务仍会按参考实现自动签发 APNs 身份并让原厂 `apsd` 重载。`account`、`store` 和 `apns` 的原厂服务配置继续由现有 `apple_services.py` 管理，新增套件不会改变其启动条件或 Mach 注册。

## 5. 校验与失败边界

`apple_services.py --verify` 会在读取实际辅助 APFS 时调用套件校验。它检查四个运行文件的摘要、完整注入行和两个 FairPlay 作业，重复标签或自定义改动作业都会导致验包失败。打包元数据记录套件版本、参考提交和文件摘要。

宿主回归使用人工构造的 Mach-O 验证加载和安装规则，覆盖错误架构、PAC ABI、文件类型、签名、动态依赖、行为标记、摘要、大小、路径穿越、清单重复字段、符号链接、注入冲突、缓冲区上限、原子拒绝和验包篡改。Linux 宿主还会执行生成的 `enable` 脚本，确认它拒绝地址链接、替换普通外部地址文件、生成 `0600` 本地地址并继续 `exec` 目标程序。

官方 v78 启动镜像里的真实参考产物曾作为结构取证输入。当前交叉构建的三份真实产物已经通过清单检查，并写入 System03 辅助 APFS 的 XNUP 后完成严格回读。回读确认 Anisette 为 arm64e PAC 可执行文件，NAC 为非 PAC arm64 可执行文件，身份库为 arm64e PAC 动态库；三个文件都只链接允许的系统路径并带 ad-hoc CodeDirectory。回读还核对了两个 launchd 作业、身份注入行和全部文件摘要。

宿主无法执行下列行为。首次设备启动需要验证回环监听、ADI 登记、Apple ID 登录与双因素、NAC 签名、APNs 证书写入和原厂 `apsd` 重载，也要核对重开、网络失败、摘要失败和续签时已有身份不被破坏。证书签发依赖 `.local` 外的设备密钥，宿主测试不会请求 Apple 服务或生成生产证书。当前参考提交新增的 IDS 能力还需要在将来加入 `identityservicesd` 注入范围并单独完成宿主和真机验证。
