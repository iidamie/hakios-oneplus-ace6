# Apple 服务 12 · 脱离 Mac 的 FairPlay 身份服务

目标为 PLQ110、iOS 26.6.2（23G90）和 System03。本轮在独立 `apple-services` 分支增加了显式选择的机内 Anisette、NAC 和 APNs 身份服务打包入口，并补齐 APNs 原厂依赖校验。没有修改原 `dev` 工作目录，没有连接设备或生成真机载荷。

## 服务入口

- 新增 `--fairplay-suite` 打包参数。清单固定参考仓库提交 `3eb1d045885fee477f614d2b696e014e57d9fba2`，记录三个本机编译产物的相对路径、大小和 SHA-256。
- Anisette 角色只接受带 PAC ABI 的 arm64e 可执行文件，NAC 角色只接受非 PAC arm64 可执行文件，身份注入角色只接受 arm64e 动态库。三个文件都必须带可解析的 code signature SuperBlob 和 CodeDirectory、允许的系统动态依赖、当前参考实现的接口和行为标记，以及 26A434 `AppleAccount` 与 `apsd` 的固定摘要。
- 通过校验后，辅助卷新增 `/hakios/bin/fairplay/` 和 `/hakios/lib/fairplay/`。两个 root 作业先通过 `enable` 原子写入 `0600` 的本地 Anisette 地址，再进入原服务进程。`RunAtLoad` 与 `PathState` 同时覆盖首次启动和之后的重开。
- `/hakios/etc/inject.conf` 只把身份库注入 `accountsd`、`akd`、`appleaccountd` 和 `Preferences`。它没有增加商店下载、安装或按页解密的注入目标。NAC 原件仍会在缺失或临期时签发并安装 APNs 身份，再让原厂 `apsd` 重载，因此套件配置名明确为 `identity-apns`。
- 打包元数据记录套件版本、参考提交和四个运行文件摘要。严格验包会读取实际辅助 APFS，核对文件摘要、注入行和两个 FairPlay 作业。
- 未传 `--fairplay-suite` 时不增加文件、作业或注入项。三个参考工具继续来自本机构建目录，仓库和载荷不携带 Apple 二进制或设备身份材料。

## APNs 原生依赖

`apns` 配置现在要求原厂 `configd`、`mDNSResponder.reloaded`、`notifyd`、`securityd`、`timed` 和 `trustd` 仍以 23G90 的可执行文件和作业身份注册。缺失服务、注册冲突、禁用或替换执行文件都会使配置失败。旧版清单只检查这条新增的 APNs 依赖，已有账户与商店配置继续把完整依赖检查绑定到第 2 版。

## 宿主结果

- `test-fairplay-services.py` 在 Windows Python 3.11 与 WSL Python 3.12 下通过。人工 Mach-O 覆盖套件加载、原子安装、重复安装、注入隔离、辅助卷读取器适配和验包篡改。反例覆盖错误架构、PAC ABI、文件类型、签名结构、动态依赖、行为标记、清单引用、大小、摘要、路径穿越、重复字段、符号链接、作业冲突、注入冲突和缓冲区上限。
- WSL 执行了生成的 `enable` 脚本。地址文件为符号链接时脚本返回失败并保留链接目标，普通外部地址文件会被替换为内容正确的 `0600` 本地地址，随即成功 `exec` 后续程序。
- 使用人工服务套件调用实际 23G90 System03 的 `stage_job_cache`。与原厂缓存相比只增加两个 FairPlay 作业，辅助树文件与作业映射通过同一套验包函数。人工 Mach-O 只用于覆盖打包接线，没有放入可启动载荷。
- `test-apple-services.py` 在 23G90 System03 上通过。默认、账户、商店、APNs、组合和六组选择的两个缓存版本均通过，APNs 六个依赖及六个错误用例通过，既有原生 UI 检查及七个错误用例也通过。
- 启动缓存专项确认未选择套件时，默认缓存与基线提交逐字节一致。六个原厂服务组和组合配置均可重复配置，冲突时输入保持不变。旧版与第 2 版载荷的严格回读继续通过，第 2 版回读报告 10 个账户/商店依赖、六个原生 UI/bundle、六个 APNs 依赖，并将 `fairplay_services` 报告为空。
- 使用公开 v78 启动镜像解出的真实参考产物做结构取证。非 PAC `redwood_nacd` 和 arm64e `libredwood26_store.dylib` 通过架构、依赖、签名结构与行为标记检查。v78 早于当前固定提交，它的 `redwood_anisetted` 缺少 `/login_code` 标记，被当前清单规则拒绝。原始镜像、工具和日志只保存在忽略目录。

本机没有当前参考提交使用的 iPhoneOS SDK、`apple-auth`、Unicorn 静态库和 MbedTLS 构建产物，因此没有生成当前提交的三个工具，也没有生成含 FairPlay 套件的完整 XNUP。宿主检查证明打包、拒绝条件和辅助卷校验逻辑，无法证明当前工具的真实登录、NAC 签名、APNs 证书生成、双因素、证书续签或原厂 `apsd` 重载。上述项目均待取得当前提交的构建产物并进行 Ace 6 上机验收。
