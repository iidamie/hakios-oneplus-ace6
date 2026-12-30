# battery-63 · UFCS 原厂服务接口与充电泵宿主验证

- 将同机 Android 守护进程及内核模块与原厂源码对照，确认 `/dev/ufcs_dev` 命令长度、ioctl、材料交付及固件认证边界。23G90 仍缺原厂认证提供方及运行环境。[接口分析](../analysis/battery-63.md)
- 完成 SC8517 BYPASS 低层启动、停止及物理 watchdog 设置。GENI 模型覆盖原厂写入顺序、启停读回、启动各阶段 NACK、回滚和输出未关时保留所有权。
- 实现 PLQ110 MOS 阻抗十点平均和动态电流投票。宿主验证了无效采样、所有档位、停止投票及 PDO 向下取整。模式 11 继续进行 5 V 能力探测，启停和阻抗投票待接入有真实会话认证的高功率状态机。
- Clang／GCC ASan／UBSan 宿主回归覆盖既有 SDP、DCP、QC、SN28、USB 保护、电池发布与 UFS。23G90 内核完整构建 105／105 单元。沿用现有 System03。PLQ110 保持原厂 Android，集中真机验收待认证、ADSP watchdog 续期和动态保护执行链接通后进行。
