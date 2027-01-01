# battery-84 · PM8550 六路板级温感

在同机原厂 Android 上，核对了 `horae` 的拟合线程读取、设备树路由和六路 PM8550 的 18 组同次 ADC／IIO 读回。Ace 6 的 UFCS 探测现可从现有 SDAM0 采样线程读取这六路 Gen3 温感。USB 接口过热保护和 BTB 采样优先。探测结果记录有效的板级温感，供后续外壳温度链路验收。[配置与取证](../analysis/battery-84.md)

## 验证

- Clang 和 GCC ASan/UBSan 宿主回归通过。新增覆盖同机全组 IIO 换算、GPIO4 状态检查、过期与单路失效、超时后恢复 Gen4 采样。既有 USB 温控、UFCS、SC8517、SDP／DCP／QC、SN28、IOKit 和每编译器 1367 项 UFS 回归通过。
- 23G90 内核完整构建 105/105。此轮原厂真机取证使用 Android。HakiOS 六路出样与现有 5 V 探测的综合真机验证待做。
- 当前高功率路径仍在开发。后续验收包括原厂外壳温度模型、首次 PDO 请求、运行时功率曲线和 SC8517 持续看门狗。
