# interactive-22 用户态图形与 DPU 优化

本轮重点检查 Metal、AIR、Mesa 用户态图形链路，并同步审查 DPU 硬件合成。Metal、AIR/Mesa 用户态组件和内核已完成构建，宿主回归通过，真机验收尚未进行。

## K90 参考更新

本轮将 K90 参考仓库快进到 99bee48，并检出最新组件引用。内核已更新到 aec1d45，用户态为 e7ff60d。审阅 K90 用户态提交 5135c76 和 e01ea0a，以及内核提交 b0851fe 后，将 varying 名称链接和动态光栅器状态作为本轮移植目标。K90 已有的 texture allocation 锁收窄及 packed16_served 初始化同步也与 Ace 6 当前实现一致。最新内核提交没有改动 K90 的 DPU 路径。

## Pipeline 缓存容量

interactive-21 记录到 backboardd 从 512 条 harvest 记录中成功预热 450 条 pipeline。pipeline 空闲缓存缺省上限为 384。预热线程逐条保留 pipeline 后释放引用，因此在没有并发前台使用的情况下，缓存超过上限会按最旧空闲项逐出至少 66 条刚预热的 pipeline，之后首次使用这些 pipeline 时仍需重建。

缺省空闲缓存容量已提高到 512，覆盖本次观测到的最大成功预热集合并留有少量瞬时 pipeline 空间。代价是可能多保留部分 pipeline 内存。运行时仍可用 ANNIBALE_PIPE_IDLE_MAX 按进程覆盖。该改动尚未经过设备验证，也没有当前数据证明其已改善交互延迟。

interactive-21 的 shader-cache roots 与所记录的用户 pipeline replay 均就绪，replay refused、corrupt 和 pending 均为零。IR3 stores 集中在此前未被缓存覆盖的 Runner、Spotlight、cameracaptured、MapKit SnapshotService 和 MediaRemoteUI 进程。现有证据不支持把缓存路径失效归因于这些首次 stores。

## DPU 多图层

interactive-21 的 4,938 个 DPU helper 帧没有多图层 blend 或 inset video 样本，因此不能据此判断 DPU 多图层路径性能或兼容性。既有实现已覆盖特定 RGB overlay 以及 NV12 视频与全屏 BGRA UI 的组合。

本轮新增无 BGRA overlay 的全屏 NV12 VIG 双管线路径。宿主用例暴露出初始实现会跳过软件 YUV 绘制，也漏掉 NV12 缓冲暂存，导致硬件读取未初始化缓冲区。根因是暂存 NV12 与复制 BGRA overlay 共用一个分支。现在分离这两项工作，让纯视频路径暂存 NV12 并保留并行分片，不写回 RGB 扫描缓冲区。用例检查了暂存像素、VIG pipe 选择、全屏 DPU 像素统计和 RGB 扫描缓冲区保持不变。

审计发现软件 YUV 转换和 CSC10 都接受 BT.2020 matrix 9/10，DPU 合成准入却只接受 9，matrix 10 因此错误退回软件合成。统一由 fbDpuYuvMatrixSupported() 检查已实现的矩阵集合，准入增加 matrix 10。回归覆盖支持与拒绝的矩阵 ID，并核对 matrix 9/10 在 full-range 和 limited-range 下的 CSC 寄存器完全一致。当前软件转换本身将两种 BT.2020 标记映射到相同系数，因此该 DPU 行为与现有软件路径一致。

interactive-21 没有多图层或 inset video 样本，不能据此判断其他图层几何或组合的性能。

## Metal、AIR 与 Mesa

Metal 编码器此前把 setCullMode:、setFrontFacingWinding:、setTriangleFillMode: 和 setDepthBias:slopeScale:clamp: 作为空操作处理，AIR 也把 cull_face 固定为 PIPE_FACE_NONE。本轮将四项编码器状态记录到 draw work，再传入 AIR。AIR 根据 Metal 枚举创建 Gallium 光栅器状态，并用每个 render pipeline 八槽 LRU 缓存复用状态。无效枚举返回明确错误，非有限 bias 输入归一化为零，替换缓存项前会解除绑定并通知共享 Gallium 上下文。

AIR varying 链接改为以 user(...) 中的语义名匹配 vertex output 与 fragment input，并在 NIR lowering 前更新输入 location 和 inputs_read。shader cache 版本升至 4，旧 slot 布局缓存会重新翻译。

同步对象等待现在会在全局锁外查询 IOKit fence，并以 generation 校验结果，避免 fence 往返期间提交线程无法发布新 fence。批量 reset/signal 先验证完整 handle 列表再更新状态。

## 验证范围

- 内核提交 b444cef5，用户态提交 882908b，均已推送到各自 dev 分支。顶层仓库固定这两个确切组件引用。
- 源码对照了 interactive-21 的 pipeline replay、shader cache、frame timing 与 DPU counters。
- WSL GCC 和 Clang 加 ASan/UBSan 运行 devices/ace6/gpu/direct-metal/test-dpu.py，覆盖原用例及新增全屏 NV12 暂存、VIG 合成和 BT.2020 matrix 9/10 CSC 对照用例，通过。
- WSL Clang 加 ASan/UBSan 运行 tools/mesa/tests/test-air-rast-cache.py，覆盖枚举映射、非法枚举、bias 归一化、状态缓存 LRU 与销毁，通过。
- WSL 交叉构建 Metal 用户态组件通过，产物为 arm64e dylib 与 bundle。
- WSL AIR/Mesa 构建通过，Ninja 完成 823 个目标并链接 arm64e libannibaleair.dylib。
- bash ios26-work/build-kernel-ace6.sh 完整链接 mach.development.bcm2837，大小 20,706,696 字节。构建记录到 Metal 的 nullability 警告和 Mesa 对 syscall 的弃用警告，没有阻断编译。真机测试尚未执行。
- 原始设备日志和采样帧仍保存在 kernel 仓库的未跟踪 ios26-work/ace6-23g90-resident/interactive-21-device-test 目录。
