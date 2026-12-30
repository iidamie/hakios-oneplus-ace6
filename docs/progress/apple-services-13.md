# Apple 服务 13 · 构建当前 FairPlay 参考工具

目标为 PLQ110、iOS 26.6.2（23G90）和 System03。本轮在独立 `apple-services` 分支补齐 Linux x86_64 到 iOS arm64/arm64e 的本地交叉编译依赖，构建并签核当前参考提交的 Anisette、NAC/APNs 与身份注入工具。没有修改原 `dev` 工作目录，没有连接设备或执行上机测试。

## 参考版本与构建

开始构建后核对远端，参考仓库 `main` 已从 `3eb1d045` 前进到 `f8cc66343be075d99d8eba204110374ce1972001`。本提交固定后者。当前源码在 NAC 中增加 `ids-validation`，在身份库中增加 IDS 验证和软件 EC-P256 路径；Anisette 源码与三个工具的依赖版本没有变化。Ace 6 套件继续使用 `identity-apns` 配置，本轮没有把 `identityservicesd` 加入注入目标。

新增 `devices/ace6/build-fairplay-reference.sh`。脚本固定参考提交、SDK、Unicorn、iOSStore、apple-auth、MbedTLS、MbedTLS framework 子模块和宿主 ldid，并完成以下步骤。

- 从固定提交生成 arm64e apple-auth/MbedTLS 和 arm64 Unicorn/iOSStore 静态库。apple-auth 的参考补丁在临时 LF 副本中应用，宿主没有改写参考仓库。
- arm64e MbedTLS 与 apple-auth 使用 Clang 20，避开 MbedTLS v3.6.2 在 Clang 24 上新增且被 `-Werror` 拒绝的字符串诊断。
- Unicorn 按固定源码实际使用的 `PROT_WRITE | PROT_READ | PROT_EXEC` 文本去掉初始映射执行位，并使用真实目标 `bundling_target`；NAC 链接加入当前源码新增的 `libcompression`。
- 宿主 Apple ld64 956 通过 LLD 23 生成的最小二进制系统库桩读取 SDK 中真实 install name，再完成 arm64e PAC 最终链接。LLD 23 单独链接会把目标写成普通 arm64。三个最终产物只记录 `/usr/lib`、`/System/Library` 中的真实依赖。
- 固定 SHA-256 的 Procursus ldid 为三份产物写入 ad-hoc CodeDirectory，随后由 `fairplay_services.py manifest` 严格检查。使用同一依赖目录再次运行仓库脚本，重产物与本轮产物逐项同摘要。

三份真实产物的清单结果为：

| 角色 | ABI | 字节 | SHA-256 |
| --- | --- | ---: | --- |
| `redwood_anisetted` | arm64e PAC00 可执行文件 | 985808 | `7071f58d74714c17771ea131c420fe9d1b943590c6c45bfb075ad3c5e7b83870` |
| `redwood_nacd` | 非 PAC arm64 可执行文件 | 3207168 | `cb03f8178f277b2d6d56cf13b4a6ec10f42b4b769d055c66615ed16adeea66d3` |
| `libredwood26_store.dylib` | arm64e PAC00 动态库 | 477760 | `ac4fae45c52a7b86b6f6d199e1bd1961c05c7fc05bb78d9b81d8729b19b2aeb1` |

加载器同时核对了允许的动态依赖、CodeDirectory、当前参考提交的身份、Anisette/FairPlay 行为标记、NAC 与 APNs 标记，以及当前提交新增的 `ids-validation`、`IDSValidationQueue`、`SecKeyP256Private` 和 IDS 初始化标记。Ace 6 套件当前仍只注入 `accountsd`、`akd`、`appleaccountd` 和 `Preferences`。

## 宿主回归

- `test-fairplay-services.py` 在 Windows Python 3.11 与 WSL Python 3.12 下通过，覆盖人工 Mach-O 的加载、失败拒绝、原子安装、注入隔离、辅助卷读取适配和验包篡改。
- 使用本轮真实 `suite.json` 调用 `stage`、`metadata` 与 `verify_tree`，三个产物、`enable`、两个作业和身份注入行完成安装与严格回读。
- `test-apple-services.py` 在 23G90 原厂文件和 System03 上通过。默认、账户、商店、APNs、组合及六组配置的两个缓存版本均通过；APNs 六项原厂依赖、六个 APNs 反例、原生 UI 和七个 UI 反例通过。
- 启动缓存专项确认默认缓存与基线逐字节一致，六个服务组和组合配置的重复执行、原子失败保持通过。旧载荷审计的九个反例继续通过，System03 打包接线只在原缓存上增加两个 FairPlay 作业。
- 用固定 System03 和 23G90 原厂文件重建辅助 APFS，再生成含真实 FairPlay 工具的 XNUP。重建后的辅助卷相对基线新增六个 FairPlay 路径，只修改 `etc/inject.conf` 与 `xpc/launchd.plist`。XNUP 为 40171672 字节，SHA-256 为 `cc7079d7e5d435c7ad91180fb847de9b2a5841b1663095ec1d5c7fc498fe7228`。
- `apple_services.py` 严格读取该 XNUP 及辅助 APFS，报告 `verified=true`、参考提交 `f8cc66343be075d99d8eba204110374ce1972001`、三个 FairPlay 产物和两个 FairPlay 作业。辅助缓存包含 560 个作业，原六个 Apple 服务组、账户/商店依赖、原生 UI/bundle 和六项 APNs 依赖全部保持通过。
- `py_compile`、脚本语法和 `git diff --check` 通过。日志、依赖源码、固定 SDK、ldid、签名工具和载荷都保存在独立工作树的忽略目录，不进入提交。

## 未验证范围

本轮验证覆盖真实产物的交叉编译、ABI/签名/链接结构、打包安装和从 APFS 回读。设备上的回环监听、ADI 登记、Apple ID 登录、NAC 签名、APNs 证书生成、续签与原厂 `apsd` 重载均未执行。身份库新增的 IDS 代码尚未注入 `identityservicesd`，iMessage、FaceTime 和相应网络流程留待后续适配与上机验收。
