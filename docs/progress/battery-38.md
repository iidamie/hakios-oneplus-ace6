# battery-38 · PLQ110 SDP 用户暂停、温控、过压与动态 FV

## 本轮依据

- OnePlusOSS SM8750 充电源代码固定版本 `b8d60e4ca773ae7ffcfa62fe9611f2454561b556`
- `device-info/battery-06-stock/stock-live.dts`
- 已完成的 battery-37 SN28 认证、UFS CV 记录和 USB-C 双 NTC 资格链

原厂有线驱动把 `COMM_ITEM_CHARGING_DISABLE` 和
`COMM_ITEM_CHARGE_SUSPEND` 作为两个独立的 `USER_VOTER`。温区来自壳温，邻近温区转换使用动态阈值和迟滞。`oplus_comm_check_fv_over()` 要求处于普通充电阶段，连续三次超过温区的 `sw_over_fv_mv` 后才启用 `OVER_FV_VOTER`，将 FV 再降低 10 mV。充满和拔出时清除该状态。

## 代码改动

- `Ace6SdpPolicy.h` 增加原厂温区阈值迟滞、动态区域状态、三次过 FV 计数器和 10 mV 过压降额。FV 候选现在组合 UFS CV 降额与已锁存的过 FV 降额。
- 复核原厂 `oplus_gauge_*_temp_thr_update()` 后修正跨多个温区时的迟滞边界。下降转换将越过的边界提高 2°C，上升转换将上一边界降低 2°C，反向转换前持续保留该边界。
- `ace6_battery.c` 在 `ace6_battmgr=7` 的完整 SDP 快照中维护温区和过 FV 状态。只有认证、量计、连接器、Type-C 受电角色、充电状态和投票来源全部有效时才生成启动计划。
- 正常启动按原厂保护顺序逐项确认 `CHARGE_ENABLED=0`、ICL、FV、FCC、`CHARGE_ENABLED=1`。保护或用户暂停时按输出禁止后 ICL 为零的顺序停充。单个 SET 超时或拒绝会关闭并重新建立 PMIC GLINK 通道，下一轮重新评估。
- 用户暂停和输出禁止只接收本次策略已经启用后相应 PMIC 属性的读回，不从电流方向、状态猜测或陈旧样本推导。
- `test-battery-pmic-state.py` 新增温区迟滞、三次过 FV、用户停止、FV 合成和 SET 计划覆盖。

## 宿主回归

- `battery-35-verify.sh host` 通过。Clang/GCC ASan 与 UBSan、PMIC GET/SET、GLINK 分片回复、USB 通知、SN28 读写、UFS 模拟和 Darwin 电池发布均通过。新增温区上升、下降、跨区和反向边界测试通过。
- 23G90 内核完整构建通过，`compiled 104 of 104`，内核 SHA-256 为 `4344230405056978f56d0f5ba4bf21724bfe60d99c52b795f51edcbd77722d13`。构建复用了已记录的 System03、Boot、Stage1、Wi-Fi 对象和 1021/1023 字节展开参数。新的系统卷没有重建。
- `battery-38-pack.py` 已生成载荷 `build-env/artifacts/battery-38-payload/ace6-23g90.xnup`，大小 38,752,248 字节，SHA-256 `8015bfbab1c1274a4c327f10437bd7b26ac32d72de76218c901b82c219334617`。封装 cmdline 为 979 字节，展开后为 1021/1023 字节并包含 `ace6_battmgr=7`、`loader_return_after=0` 和空的 `exec_deny=`。
- `battery-38-run.py verify` 已通过 Windows 载荷读回检查。`battery-38-run.py boot` 只在电池存在充电需求时使用，`monitor` 采集 PMIC、电池发布、Wi-Fi、崩溃和五指返回日志。
- 打包脚本同时更新 manifest 的 `boot_args`，清单与载荷实际 cmdline 已核对一致，避免后续复用时误用旧的 `ace6_battmgr=5` 参数。

## 真机验收边界

本轮已完成一次集中真机运行，设备电量为 98% 后启动 battery-38。RAM 载荷启动、USB 双向 65,536 字节校验和五指返回均通过。拔插边沿也已捕获，日志先出现 `PMIC USB input present=0`，随后恢复为 `present=1`。

正常 SDP 充电验收未通过。SN28 GENI 首次量计采样返回 `result=7 (XgRestore)`，日志为 `sample failed ... safe=0` 和 `stopped after gauge restore error`。因此 iOS 没有发布电量快照，界面电量为空，策略安全地阻止了充电 SET。SDP 日志持续显示 `blocked=0x2d2`，其中包含量计、连接器、pack、discharge 和 votes 阻止位，ICL/FCC/FV 没有写入。PMIC 读回仍为 ICL 1.5 A、FCC 6.5 A、FV 8.9 V，不能视为本轮策略结果。

运行归档在本地 `build-env/platform-qualification/ios26-work/battery-38-run-20261227-031424/`。五指返回标记、UFS `Data exit ... restored=1`、Wi-Fi 退出和 86 份 CRC 校验控制台快照均已保留。当前不能把本轮标记为 SDP 正常充电通过，待修复 SN28 GENI 恢复根因后再进行集中复验。

## 未解决或未覆盖

- iOS 没有对应 Android MMS 用户界面的写入入口。当前实现只接受 PMIC 已发布的输入挂起和输出禁止读回，未伪造或强制创建用户投票。
- 壳温专用 MMS 提供者尚未在 HakiOS 中独立存在。SDP 资格链沿用 SN28 原厂电池温度，并保留 USB-C 双 NTC 保护。壳温与电池温度明显不一致的场景仍需真机数据确认。
- 电池健康详情页持续加载的问题属于 PowerLog/SMC 链，未在本轮改变。
