# Apple 服务 14 · 启用 IDS validation 与 identityservicesd

目标为 PLQ110、iOS 26.6.2（23G90）和 System03。本轮在独立 `apple-services` 分支把参考提交 `f8cc66343be075d99d8eba204110374ce1972001` 新增的 IDS validation 路径接入 Ace 6 打包配置。没有修改原 `dev` 工作目录，没有连接设备或执行上机测试。

## 配置与运行链

- FairPlay 清单升级到第 2 版 `identity-apns-ids`。身份注入由四个目标扩为 `accountsd`、`akd`、`appleaccountd`、`Preferences` 和 `identityservicesd`。上一轮第 1 版 `identity-apns` 清单继续可加载、安装和严格回读。
- `enable` 将 `/private/var/hakios_sapd` 调整为 `0755`，继续以 `0600` 原子写入本地 Anisette 地址。当前 `redwood_nacd` 以 root 自动创建 `0644` 的 `nac_signer.conf`，其中包含回环端点 `127.0.0.1:19836`、启用位和随机 nonce；mobile 进程因此可以读取配置并完成带 nonce 和请求编号的 `ids-validation` 桥接。
- 产物校验新增对 `redwood_nacd` 的托管配置、回环端点、启用位、IDS validation 和 ESS 初始化标记检查。身份库已有的 `IDSValidationQueue`、`SecKeyP256Private`、紧凑私钥和响应处理标记继续作为当前参考提交的必要条件。
- 按参考提交的保护范围，在 Ace 6 启动缓存中设置三个原厂作业的 Jetsam 下限。`identityservicesd` 为 96/72，`imagent` 为 80/64，`imcore.imtransferagent` 为 64/48。`imagent` 原有的 `JetsamMemoryLimit=3000` 和其他作业字段保持不变。
- 打包器在修改前核对三个原厂作业的路径、标签、可执行文件和 mobile 身份。缺失作业、重复标签、更改可执行文件、非法内存属性或注入冲突会原子拒绝。当前配置可以把上一轮由本套件写入的四个目标注入行升级为五个目标；任意自定义冲突行继续拒绝。

## 宿主结果

- `test-fairplay-services.py` 在 Windows Python 3.11 和 WSL Python 3.12 下通过。新增覆盖当前配置加载、三个原厂作业保护、字段保留、升级注入、旧版回读、旧版降级拒绝、缺失身份目标、缺失或篡改受保护作业、重复标签和非法 Jetsam 属性。
- Linux 宿主执行生成的 `enable` 脚本，确认 `0700` 状态目录被调整为 `0755`，异常地址链接使启动失败且不改目标，普通外部地址被替换为 `0600` 本地地址，随后成功 `exec` 目标程序。
- 使用本轮真实 `suite.json` 调用 `stage`、`metadata` 和 `verify_tree`。结果固定为第 2 版 `identity-apns-ids`，五个注入目标、两个 FairPlay 作业和三个受保护原厂作业全部通过回读。
- 在 23G90/System03 的真实启动缓存上重新执行打包接入。相对无 FairPlay 的基线只新增两个 FairPlay 作业，并只修改 `identityservicesd`、`imagent` 和 `imtransferagent` 三个作业的 Jetsam 属性；新增作业和修改集合与预期完全一致。
- 重新生成含真实 FairPlay 工具的辅助 APFS 和 XNUP。新 XNUP 为 40171672 字节，SHA-256 为 `e806ce8b4caf66e1456b7437a0ed6be665ed95e90cdc3e5bb576625cb7ebe983`。
- `apple_services.py` 严格读取新 XNUP，报告 `verified=true`、`identity-apns-ids`、两个 FairPlay 作业及 `identityservicesd`、`imagent`、`imcore.imtransferagent` 三个受保护作业。六个原有 Apple 服务组、账户/商店依赖、六个原生 UI/bundle 和六项 APNs 依赖继续通过。
- 上一轮 `identity-apns` XNUP 也由当前代码完成严格 APFS 回读，报告 `protected_jobs=[]`，保持旧载荷兼容。`py_compile`、`bash -n` 和 `git diff --check` 通过。

## 未验证范围

宿主测试验证了二进制标记、配置读写条件、注入范围、launchd 缓存和 APFS 回读，没有运行 iOS 可执行文件。设备启动后仍需确认 `redwood_nacd` 在 root 下生成的配置文件、`identityservicesd` 对配置的实际读取、nonce 交换、ESS 初始化、`validation_data` 注入及失败回退。iMessage 注册、PQ3/Tetra 收发、FaceTime 音视频和三个 Jetsam 下限的实际效果均待 Ace 6 上机验收。
