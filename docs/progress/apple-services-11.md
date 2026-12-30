# Apple 服务 11 · Apple ID 与 App Store 宿主适配

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03。本轮在独立 `apple-services` 分支完成原生账户与商店的第 2 版启动配置，并把两条链路的前置条件加入打包和验包。 [联合载荷基线](apple-services-10.md)

- App Store 恢复原厂 `amsaccountsd` 的 `RunAtLoad`，以及 `itunesstored` 首次按需启动后的条件保活。其他服务保留原有启动策略。
- Apple ID 检查 Settings、Apple ID Setup、AuthKitUIService 和两个 AuthKit 双因素对话框的原厂可执行文件与扩展注册，并检查通知、系统时钟、钥匙串和信任服务的作业配置。
- App Store 检查 System03 中的应用 bundle ID 和 arm64 可执行文件，以及账户、DNS、信任、LaunchServices 和原厂安装服务的 Mach 注册。已提取的原厂 rootfs 缺少 App Store bundle，应用自身的检查依据是有摘要校验的 System03 和 bundle 结构。

## 宿主回归

- 默认缓存、六组单独配置和组合配置通过既有启动缓存矩阵。第 1 版和第 2 版均验证了单独账户、单独商店和组合选择。七个错误用例被拒绝，覆盖商店启动项缺失、应用执行文件或 AuthKit 扩展缺失、`installd` 缺失、信任服务运行用户改变及 Mach 注册冲突。
- 新旧两个联合 XNUP 均通过严格回读。第 2 版 XNUP 复用第 10 轮的 FPFS 内核、System03、Boot、Stage1 和启动参数。回读确认辅助卷只改变 `xpc/launchd.plist`，文件内只有 `amsaccountsd` 和 `itunesstored` 两条作业发生变化。Windows 复核了输出摘要。

在项目根目录运行宿主专项。完整载荷验包沿用第 10 轮命令，第 2 版回读结果还会列出依赖和 bundle 的验证依据。 [载荷验包命令](apple-services-10.md#宿主结果)

```sh
python3 -B hackios-xnu-kernel/devices/ace6/test-apple-services.py \
  --original /path/to/rootfs --system /path/to/system-23g90.apfs
```

账户登录和双因素交互、商店目录加载及正常安装仍需设备验收。本轮验证范围为离线包内容、服务注册和启动条件。
