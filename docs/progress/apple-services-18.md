# Apple 服务 18 · Apple ID 验证失败排查与 Anisette 配置权限修复

本轮排查 PLQ110、iOS 26.6.2（23G90）真机进入 Apple ID 登录流程后出现的“验证失败，发生未知错误”。设备能够启动到桌面，原厂 `MiniFairPlay`、Wi-Fi、APFS Data 和图形路径保持工作，控制台没有内核 panic、异常重启或 APFS 写错误。失败发生在账号验证阶段，此前没有再次单独执行 App Store 安装流程。

## 已确认的根因

两个 FairPlay 守护进程都以 root 启动，但 23G90 原厂作业定义中的 `akd`、`accountsd`、`appleaccountd` 和 `identityservicesd` 都明确指定 `UserName=mobile`。注入库通过读取 `/private/var/hakios_sapd/anisette_url.txt` 决定是否把原厂 ADI 请求转给本机 `127.0.0.1:6969` 的 Anisette 服务。

`fairplay_services.py` 生成的 `enable` 脚本先执行 `umask 077`，原先把临时地址文件设为 `0600 root:wheel`。目录虽然已调整为 `0755`，mobile 进程仍无法读取该文件。读取失败会让注入库把本机中继视为未启用，随后进入参考实现禁止的硬件 `AKADIProxy` 回退。Ace 6 没有参考机上的硬件 ADI，这会在账号验证阶段表现为未知错误。固定参考提交写入同一配置时使用 `0644`，`redwood_nacd` 的 `nac_signer.conf` 也按 `0644` 让 mobile 进程读取。

## 修复

- `enable` 在原子重命名前把 Anisette 地址文件设为 `0644 root:wheel`。该文件只包含回环地址 `http://127.0.0.1:6969`，不包含账号秘密；状态目录保持 `0755`，NAC 私有状态目录仍由 `umask 077` 创建为仅 root 可访问。
- 宿主回归同时检查生成脚本文本和真实 Linux 执行后的文件模式。Windows Python 与 WSL Python 的 `test-fairplay-services.py` 均通过，覆盖原厂配置替换、异常符号链接拒绝和目标 `exec`。
- 使用当前真实 23G90/System03 启动缓存重新打包，未改动已构建内核和五个 FairPlay 产物。新 XNUP 为 40236040 字节，SHA-256 为 `a044091fd648518545075e4a2f29de1a43a0dacc10a24f19dde4f9273f36271a`，辅助 APFS SHA-256 为 `42d8b10264fe23d95c6fd7e4fc4ff7bd5f6dc06219808e268c510446e7f50ed4`。
- `test-apple-services-joint.py` 对新载荷通过严格审计。六组原生服务、五角色 FairPlay 套件、十个账户/商店依赖、六个 APNs 依赖、三个受保护原厂作业、七个联合内核符号和五项负向控制均保持通过。独立 `apfsck -c` 对辅助卷返回成功。

## 复测状态

修复后设备未出现在 ADB 或 Fastboot 中，因此本轮没有把新载荷重新写到设备，也没有把 Apple ID 登录记为真机通过。新载荷已经保留在忽略目录 `.local/apple-services-18/payload/`，设备重新连接后可直接复测。若仍失败，应优先检查注入库的 `/private/var/tmp/store_console.log`、`/tmp/redwood_nacd.log`、Anisette `/health` 和 `akd` 的 Anisette 错误码，再判断是文件权限之外的第二处运行时差异。
