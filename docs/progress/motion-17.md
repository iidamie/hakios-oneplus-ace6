# PLQ110 定位服务的同步 XPC 等待

在 PLQ110 的 23G90 上通过设置搜索复现「定位服务」卡死。两次分别采集到十个主线程样本，从未响应第 2 秒到第 11 秒均停在同一个同步 XPC 回复等待。第一次卡死后 `runningboardd` 以 `0x8badf00d` 终止 `Preferences`。重新打开设置后复现了同一条等待链。

## 真机调用链

1. `-[PUILocationServicesListController isLocationServicesEnabled:]` 在开关缓存为空时调用 `+[CLLocationManager locationServicesEnabled]`，返回地址为 `0x270632b58`。
2. `_CLClientIsLocationServicesEnabled` 经过 `0x19ca86070` 的调用进入同步查询。`0x19ca87eb0` 的 Objective-C 调用选择子为 `getLocationServicesEnabledWithReplyBlock:`。
3. Foundation 的 `__NSXPCCONNECTION_IS_WAITING_FOR_A_SYNCHRONOUS_REPLY__` 经 `xpc_connection_send_message_with_reply_sync` 等待，采样 PC 位于 `mach_msg2_trap`。上述地址均按 23G90 的未滑移地址记录。

`locationd` 启动时的日志记录两笔同名查询事务创建和释放，但无客户端标识。两笔事务均发生在本次设置进程启动前。设置卡死期间未观察到可与设置请求配对的服务端事务，也未捕获 `locationd` 写入异常或重启。由此可确认，设置卡死可以在 [motion-16](motion-16.md) 的写入崩溃未复现时发生。写入失败的错误码仍待采集。

## 验证范围

本轮 RAM 载荷仅更新本地诊断辅助卷，复用 System03、Boot、Stage1、内核、Wi-Fi 工件、运动桥及实际启动参数。辅助卷和 XNUP 回读通过。真机 USB 双向各 65,536 字节校验通过，抓取 147 份运行时尾部快照。五指返回后确认 Android 完成启动。

下一步沿原生 XPC 请求核对连接投递、服务端处理入口和回复发送，按首次缺失的环节定位故障。定位服务设置页、系统指南针与公开磁北航向仍待验收。磁力计原始数据和原生罗盘报文已在 [motion-15](motion-15.md) 验证。
