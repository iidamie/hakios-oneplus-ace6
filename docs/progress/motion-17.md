# PLQ110 定位服务卡死的取证准备

在 iOS 26.2（23G90）的 `PrivacySettingsUI` 中，`PUILocationServicesListController` 在开关缓存为空时同步调用 `CLLocationManager.locationServicesEnabled`，调用后才缓存结果。该 API 在 [motion-16](motion-16.md) 的后台探针中一直未返回。上一轮的日志顺序显示，`locationd` 在探针开始查询前已因写入异常重启。还需采集设置卡死时的主线程栈，并核对重启后的 `locationd` 如何处理查询，才能确定等待位置和两者的因果关系。

本地 RAM 诊断载荷沿用 `motion-16` 的 System03、Boot、Stage1、内核、Wi-Fi 工件、运动桥和实际启动参数。辅助卷和 XNUP 回读通过。在设置主队列连续未响应时有界采样该进程的主线程，并记录 23G90 `locationd` 对应写入调用抛出的错误码，随后让原异常继续传播。采集范围限于诊断所需的线程地址、错误状态和文件描述符元数据。复现结束后通过五指返回 Android。

磁力计原始数据和原生罗盘报文的验证证据见 [motion-15](motion-15.md)。后续在一次真机启动中复现设置搜索入口，检查主线程等待位置和文件写入错误，再按结果修正故障产生层。定位服务设置页、系统指南针及公开磁北航向仍待验收。
