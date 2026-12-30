# Apple 服务 10 · 原生服务联合载荷

面向 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03。本轮在独立 `apple-services` 分支把 `apple-services-09` 的 FPFS 内核装入 `apple-services-01` 的 Apple 服务载荷，用于将来一次验证时钟、账户、商店、iCloud、云盘与 APNs。复用已核对的 System03、Boot、Stage1 和辅助卷。XNUP 回读确认内核是唯一改变的条目，启动参数和辅助卷中的六组原厂作业配置保持一致。 [启动配置](apple-services-01.md) · [FPFS 宿主结果](apple-services-09.md)

## 宿主结果

- 联合 XNUP 已生成，校验了 System03 和 Boot 的 SHA-256、Stage1 收据和 arm64e 内核。Windows 复核了所有输出文件的摘要。
- 严格验包从 XNUP 内读取辅助卷与启动参数，核对 20 个作业的配置、Mach 服务唯一性、预期内核和 UFS System／APFS Data 启动参数。默认缓存、六组独立配置、组合、重复应用与原子失败处理的宿主回归通过。
- 九个反例均被拒绝，覆盖 `apsd` 缺失或运行用户异常、Mach 服务冲突、额外或错误的服务选项、内核不符、无效清单、条目大小不符及缺少 Data 挂载参数。

在项目根目录用此命令复核实际载荷。路径参数指向本地原厂 rootfs、System03 镜像、带同名清单的 XNUP 和已验证内核。

```sh
python3 -B hackios-xnu-kernel/devices/ace6/apple_services.py \
  --original /path/to/rootfs --system /path/to/system-23g90.apfs \
  --payload /path/to/ace6-23g90.xnup --expect-kernel /path/to/kernel \
  --expect-service clock --expect-service account --expect-service store \
  --expect-service icloud --expect-service drive --expect-service apns
```

## 运行态验收

先确认系统时钟、Wi-Fi 与域名解析，再检查 Apple ID 登录及重启持久性、商店浏览与正常安装、iCloud 同步与 FPFS 回填、APNs 原生注册与重连。本轮覆盖离线的启动条件与载荷一致性。认证、商店授权和推送注册需要通过原生服务进行设备验收。
