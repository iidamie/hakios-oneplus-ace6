# 开发指南

## 1. 环境

在 Linux 或 WSL 准备 Git、Python、Meson、Ninja、Clang、cctools 和 Darwin 链接器。板级固件构建还需要 Mu-Silicium 及其 EDK2 依赖。以下命令从主仓库根目录执行。

## 2. 检出源码

```bash
git submodule update --init --recursive
git submodule status --recursive
```

三份组件各自从官方上游同步。日常开发在顶层和需要修改的组件切换到 `dev`。各专题独立计数，参与同一轮的仓库共用完整标识，例如性能优化第 18 轮为 `interactive-18`。先推送有改动的组件，再在顶层记录准确的 gitlink 并推送。真机验收通过后同步至组件 `ace6-port` 和顶层 `main`。复现指定轮次时，先检出该轮顶层提交，再执行上面的命令。[分支与轮次约定](../AGENTS.md#5-分支轮次与提交约定)

## 3. 准备 iOS 和板级输入

准备 23G90 解包目录（`IOS`）、iPhoneOS 26.5 SDK（`DARWIN_SDK`）和本地板级输入（`ACE6_DEVICE_INFO`，默认顶层的 `device-info/`）。固件构建读取 PLQ110 的 `xbl-config-layout.json`、`memory-audit-v38/device-tree.dtb` 与 `memory-audit-v38/iomem.txt`。扩展 RAM 配置还读取 `memory-audit-v66/` 中的设备树和内存映射。Adreno 830 的输入位于 `gpu-android-v1/firmware/`。

## 4. 构建内核

```bash
bash hackios-xnu-kernel/devices/ace6/setup-linux.sh
bash hackios-xnu-kernel/ios26-work/build-kernel-ace6.sh
```

`XNU_SRC` 指向本地 XNU 12377 工作树，`XNUDEPS` 指向构建依赖，`XNU_CLANG_DIR` 与 `CCTOOLS` 指向工具链。common 构建生成 Direct Metal 使用的编译数据库、基础对象和链接参数。

## 5. 构建 loader 和 USB stage1

```bash
ACE6_RAM_PROFILE=expanded bash hackios-xnu-kernel/ios26-work/build-firmware-ace6.sh
python3 hackios-xnu-kernel/devices/ace6/package-stage1.py \
  --mu "$MU_ACE6" \
  --fd "$MU_ACE6/Build/ace6UsbPkg/DEBUG_CLANGPDB/FV/SILICIUM_UEFI.fd" \
  --fdt "$ACE6_DEVICE_INFO/memory-audit-v38/device-tree.dtb" \
  --output out/stage1/ace6-stage1-ramboot.img --purpose usb-ram-root
```

`MU_ACE6` 对应 Mu-Silicium 提交 `8471e47f5248ebbffc2e6196b683204163efe155`，需准备其依赖。

## 6. 构建用户态与 RAM 包

```bash
DIRECT_STAGE1="$PWD/out/stage1" bash tools/build-direct-metal.sh out/direct-metal
```

`DIRECT_BUILD` 默认使用 `out/direct-metal-build`，`DIRECT_BASE` 可指向预制的基础 System 目录。AIR 通过 `AIR_VENV` 与 `AIR_CROSS` 选择构建环境。Metal 使用 `DARWIN_DYLIB_LD`。顶层入口依次构建 AIR、Metal 和 Direct Metal 内核，再生成本地启动包和 SHA256SUMS。

使用已部署的 UFS System 时，传入 `--ufs-root`、`--ufs-data` 和对应收据。在 APFS Data 上启用 TrollStore 时增加 `--ipa-installer`。完整性能配置需要 `ACE6_FULL_PERFORMANCE=1` 以及 `--joint-perf-full`；启用图形缓存需同时设置 `ACE6_PRIVATE_AIR_CACHE=1`、`ACE6_PRIVATE_PIPELINE_CACHE=1`。Wi-Fi 构建使用 `ACE6_WIFI=1` 和 `--wifi-firmware`，固件按本机出厂数据核对。详见 [UFS 打包](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/ufs/README.md)和 [Direct Metal](https://github.com/iidamie/hackios-xnu-kernel/blob/bb5596d4b187def95ebc5303380de9f4c45dfaa0/devices/ace6/gpu/direct-metal/README.md)。

### System03 视频载荷

将本机的 Iris v3.5 固件放在 `hackios-xnu-kernel/ios26-work/inputs/vpu35_4v.mbn`，或用 `--vpu-firmware` 指定文件。PLQ110 的 PCIe 启动路径负责准备共享 Apps SMMU。启用 Wi-Fi 的 UFS 包默认编译并装入 VideoToolbox 插件和固件，缺少输入时打包会报告错误。`--no-iris` 供诊断对照使用。

复用已部署的 System03 时，将 `DIRECT_BASE` 指向包含该系统卷及校验清单的现有目录。日常手动返回可传 `--return-after 0`，并在 `test-resident-ramboot.py` 使用 `--runtime-usb --runtime-logs --stay-running`。打包入口的定时返回默认值为 180 秒。核对 XNUP 清单中的 `video_toolbox`、`vpu_firmware_sha256` 和 `boot_args`，使用清单指定的 Boot 卷。

### System03 手电筒载荷

Direct Metal 打包识别 PLQ110 手电筒内核后，将桥接库装入辅助卷并在 XNUP 启动参数中加入 `torch=3`。`--no-torch` 可用于单独对照，复用现有 System03 和 Boot 卷。 [驱动与验证记录](progress/torch-01.md)

### System03 环境传感器

将从本机导出的 PLQ110 SSC 注册表放到 `hackios-xnu-kernel/ios26-work/inputs/ace6-ssc.bin`，或在打包时传入 `--ssc-registry`。UFS 启动包会把注册表、环境传感器标记和 AA605 自动亮度配置库放入辅助卷。检查 XNUP 清单的 `environment` 条目，并复用已部署的 System03。[环境传感器与验证范围](progress/environment-14.md)

## 7. 宿主验证

```bash
python3 hackios-xnu-kernel/devices/ace6/gpu/direct-metal/test-performance.py
python3 hackios-xnu-kernel/devices/ace6/gpu/direct-metal/test-cpu.py
python3 hackios-xnu-kernel/devices/ace6/ufs/test-ufs.py
python3 hackios-xnu-kernel/devices/ace6/test-iris-routes.py
c++ -std=c++17 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie \
  hackios-xnu-kernel/devices/ace6/test-framebuffer-layers.cpp -o /tmp/ace6-test-layers
/tmp/ace6-test-layers
c++ -std=c++17 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie \
  hackios-xnu-kernel/devices/ace6/test-video-composite.cpp -o /tmp/ace6-test-video-composite
/tmp/ace6-test-video-composite
```

提交前核对构建产物、组件 Git 引用及对应的[迁移验证记录](progress/source-migration.md)。宿主日志、设备输入和生成镜像保存在本机。
