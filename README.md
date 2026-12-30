<div align="center">

# 一加 Ace 6 运行 iOS 26

**`hakios-oneplus-ace6` · XNU 12377 · iOS 26.6.2（23G90）**

将 [HakiOS](https://github.com/oosexgang/hakios-xnu-kernel) 移植到 **一加 Ace 6（PLQ110，骁龙 8 至尊版 / SM8750）**，保留 Android 启动和返回路径。

[亮点](#1-亮点) · [支持状态](#2-支持状态) · [体验与安装](#3-体验与安装) · [常见问题](#4-常见问题) · [工作原理](#5-工作原理) · [开发与仓库](#6-开发与仓库) · [免责声明](#7-免责声明)

</div>

> **实验阶段。** 真机验证覆盖 PLQ110 上的 iOS 26.6.2（23G90）。构建所需的系统输入、SDK 与板级固件由使用者在本机准备。

## 1. 亮点

- **真机直接运行 iOS 26**。从 RAM 引导进入桌面，已验证触控、主屏滑动、按键截图和照片 App 查看。
- **Adreno 830 硬件渲染**。Direct Metal 提交保留零拷贝和异步执行。第 33 轮核对了 QQ 球球人画面的缓冲区复用修复。
- **应用与数据保留**。UFS 上的 APFS Data 可保留应用与设置。通过运行态 USB 传入本地 IPA，由 TrollStore 安装。
- **五指返回 Android**。五指同时长按约 1.5 秒，当前配置下同步 Data 后返回 Android。

## 2. 支持状态

✅ 支持　🟡 部分支持　❌ 暂不支持 / 不列入目标

| 状态 | 功能 | 说明 |
| :---: | --- | --- |
| ✅ | 系统与基础应用 | PLQ110 可进入 iOS 26.6.2（23G90）的锁屏、主屏和设置常规页面，已验证 Safari 和照片等应用的部分使用场景 |
| ❌ | 桌面小组件 | 桌面小组件尚未完成真机功能验收 |
| ✅ | 双系统与数据保留 | 通过电脑经 USB 从 RAM 引导 iOS，五指长按返回 Android。UFS 配置使用只读 System 和可写 APFS Data，应用及数据可跨次启动保留。NVRAM 持久化需要显式启用。[UFS 记录](https://github.com/iidamie/hackios-xnu-kernel/blob/6625945fca7448c3e51dd6119aa66b160b69a5f0/devices/ace6/ufs/README.md) |
| 🟡 | 图形与显示 | AA605 面板支持 120 Hz 刷新，Adreno 830 提供 Direct Metal 硬件渲染，DPU 支持部分视频与 RGB 图层的硬件合成。桌面及 QQ 球球人场景已有真机验证，部分交互仍有长帧，RGB10 前景合成尚未完成真机验收。[显示记录](docs/progress/ace6-status.md#system03-显示刷新时序验收) · [DPU 记录](docs/progress/dpu-composition-01.md) |
| ✅ | 亮度与手电筒 | 面板亮度滑块、控制中心手电筒开关与调档可用。手电筒已验证最高档持续亮灯并手动关闭。面板硬件休眠与唤醒已在启用 `ace6_panel_sleep=1` 的启动包验证。[面板记录](docs/analysis/aa605-panel-power.md) · [手电筒记录](docs/progress/torch-01.md) |
| ✅ | 触摸与按键 | 多点触控、电源键、音量键和按键组合截图可用，可在照片 App 中查看截图 |
| ❌ | 锁屏密码 | 锁屏界面可用，尚无通过真机验收的密码设置与验证 |
| 🟡 | 声音与触感 | 已验证双扬声器外放、内置麦克风录音回放及 PMIH010X 触感反馈。语音备忘录提前停止仍待解决。[麦克风记录](docs/analysis/microphone-01.md) · [触感记录](docs/progress/haptics-01.md) |
| ✅ | Wi-Fi | 已验证联网、局域网双向传输、下行带宽修复及自动重连。[联网与重连记录](docs/progress/ace6-status.md#system03-wi-fi-重连验证) |
| ❌ | 蜂窝网络 | SIM 驻网、移动数据、通话和短信尚未完成接入 |
| ❌ | 隔空投送 | 尚无通过真机验收的设备发现与文件互传 |
| ❌ | 屏幕镜像 | 尚无通过真机验收的系统无线投屏 |
| ❌ | 屏幕录制 | 尚无通过真机验收的控制中心录屏 |
| ❌ | 无线 CarPlay | 尚无通过真机验收的车机连接 |
| ❌ | 相机 | 前后摄预览、拍照和录像尚未完成接入 |
| 🟡 | 视频与网页 | Safari 可浏览网页与播放在线视频，已观察到 720p H.264 硬解。Iris 的 H.264、HEVC 硬解样片已验证至 1080p，H.264 硬编用 320×192 样片验收，HEVC 编码使用软件路径。[视频记录](docs/progress/ace6-status.md#system03-视频编解码与-safari-合成) |
| ✅ | 应用安装 | 启用 TrollStore 的 UFS 包支持从「文件」安装本地 IPA，也可经运行态 USB 分块传输并安装。酷安与 QQ 已验证安装和启动，具体页面与其他应用按场景验收 |
| ✅ | 运行态 USB | 已通过双向各 65,536 字节的完整性校验，并用于传输本地 IPA |
| 🟡 | 传感器 | 已验证加速度计、陀螺仪、原始磁场、六轴姿态及 Safari 左右自动横屏，SSC 磁场校准与九轴四元数已验证到驱动接口。前置光感自动亮度、接近熄屏和恢复已在 PLQ110 真机验证，随 SSC 注册表一并打包。[自动旋转](docs/progress/motion-11.md) · [磁场与姿态](docs/progress/motion-14.md) · [环境光与接近](docs/progress/environment-14.md) |
| 🟡 | 电池与温控 | 已验证 SN28Z729 双电芯与整包电压、SOC、容量、循环次数、USB 供电热插拔和 SDP 充电。SDP 接入原厂认证、ICL/FCC/FV 投票及双路温感保护资格，已验证冷启动和拔插恢复。电池健康详情、充满与暂停的界面验收及其他充电协议待完成。[电池与 SDP 验收](docs/progress/ace6-status.md#system03-电池与-usb-供电) |
| ❌ | 蓝牙与定位 | 蓝牙配对、音频与卫星定位尚无可用链路。系统指南针未通过验收，定位服务设置页可能卡住，定位专项暂缓。[运动驱动记录](docs/progress/motion-14.md) |
| 🟡 | FairPlay 与 App Store | 独立分支已接入脱离 Mac 的端侧身份服务可选打包入口，覆盖 Anisette、NAC 与 APNs 证书签发，尚未在 Ace 6 上机验收。商店下载、安装和授权校验继续运行原厂代码。[移植范围](docs/analysis/fairplay-services.md) |

[真机验证记录](docs/progress/ace6-status.md) · [更新日志](CHANGELOG.md) · [功能待办](docs/backlog/README.md)

表格结构参考 [REDMI K90 支持状态](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/c5eb16fccc6373fd8ec1fc1eb45b5529032928f4/README.md#2-支持状态)，版权与许可见 [K90 文档许可证](licenses/K90-board.LICENSE)。

## 3. 体验与安装

在 Linux 或 WSL 准备本地系统输入、交叉工具链和板级固件，构建 USB stage1 与 RAM 启动包。已有 UFS System 和 APFS Data 的设备可选择 UFS 启动配置，并随包启用 TrollStore。[体验说明](docs/user-guide.md) · [开发指南](docs/development.md)

## 4. 常见问题

- **支持哪些设备？** 板级配置和真机验证覆盖一加 Ace 6（PLQ110）。
- **下载源码后还需准备什么？** 准备 iOS 23G90 的本机系统输入、iPhoneOS SDK、Mu-Silicium 依赖和板级固件。[环境与构建](docs/development.md)
- **怎样安装应用？** 启用 TrollStore 的 UFS 启动包可从文件管理器或运行态 USB 安装 IPA。[IPA 安装指南](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/ipa/README.md)

## 5. 工作原理

Mu-Silicium UEFI 初始化 PLQ110，并通过 RAM USB 加载适配后的 XNU 和启动卷。XNU 启动 iOS 用户态，Direct Metal 将绘制工作提交给 Adreno 830。UFS 配置使用只读 System 卷和可写 APFS Data 卷。定时返回、USB 停止与五指长按进入同一设备退出路径。[引导适配](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/docs/porting/ace6-ios26.md) · [图形后端](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/gpu/direct-metal/README.md) · [UFS 说明](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/ufs/README.md)

## 6. 开发与仓库

```bash
git clone --recurse-submodules https://github.com/iidamie/hakios-oneplus-ace6.git
cd hakios-oneplus-ace6
```

| 组件 | 官方上游 | Ace 6 维护范围 |
| --- | --- | --- |
| `hackios-xnu-kernel` | `oosexgang/hakios-xnu-kernel` | XNU、common、板级驱动、loader 和固件构建 |
| `hackios-xnu-userland` | `oosexgang/hackios-xnu-userland` | Direct Metal、AIR、输入桥及设备用户态 |
| `TrollStore` | `opa334/TrollStore` | iOS 26 用户态兼容和 Ace 6 打包 |

三个组件独立基于各自官方上游的 Git 历史。顶层和组件的 `dev` 分支按统一轮次记录开发快照。顶层 `main` 和组件 `ace6-port` 发布经真机验证有效的修改。顶层仓库通过子模块固定每轮的构建提交。K90 和 Ace 6 在相同官方仓库的 Fork 网络中并行维护。Ace 6 的仓库组织、文档结构及部分移植实现参考 [REDMI K90 项目](https://github.com/iola1999/hackios-redmi-k90-annibale)。板级部分实现参考 [PLQ110 社区移植](https://github.com/SUlTlUS/hackios-oneplus-ace6-plq110)。

脱离 Mac 的 Anisette、NAC 与 APNs 身份服务设计及用户态注入参考 [GIT-LINCC/nx789j-hakios-ios26](https://github.com/GIT-LINCC/nx789j-hakios-ios26)。参考工具及其依赖继续遵循各自的上游许可证，详见 [NOTICE](NOTICE)。

[文档索引](docs/README.md) · [提交与维护约定](AGENTS.md) · [更新日志](CHANGELOG.md)

## 7. 免责声明

项目处于实验阶段。UFS 部署前请按[存储文档](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/ufs/README.md)核对自己的分区布局并备份数据。本仓库的项目许可、第三方许可和文档归属见 [LICENSE](LICENSE)、[LICENSE.APSL](LICENSE.APSL) 和 [licenses](licenses/)。
