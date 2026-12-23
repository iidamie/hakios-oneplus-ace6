# PLQ110 运动传感器

## motion-01 内核传输与样本接口

K90 在相同的 23G90 系统上已经用公开 CoreMotion API 验证加速度计、陀螺仪和六轴姿态，并在 Safari 验证自动横屏。本轮优先接入运动传感器，因为 Ace 6 已有 ADSP QRTR 通道，且原厂 Android 确认其使用同款 ST LSM6DSV。PLQ110 的原厂 SSC 注册表给出的芯片安装轴向是 `-X、-Y、+Z`，与 K90 的配置一致。SSC 样本经过 DSP 的板级映射，内核保留样本轴向，避免再次应用安装矩阵。[K90 实测](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/e14f98f9464aef0e545b93202c2560fc5ec3c012/docs/progress/2026-12-21-sensors-motion-hid.md)

复用现有 ADSP IPCRTR 及 K90 的 SSC 请求编码。内核发现 QMI SNS_CLIENT 服务后按 `accel` 和 `gyro` 查找 SUID，将通过校验的事件发布为 `/dev/annibale-sensors` 只读快照。V1/V2 ioctl 保留 K90 的接口和千分单位，V2 另带 SSC 时间戳。订阅应答匹配事务编号，服务下线、SUID 变化和样本过期会使快照失效。开发入口为 `ace6_motion=1`。[K90 SSC 源码](https://github.com/iola1999/hackios-xnu-kernel/blob/f0ace83c2cb806e29fa89a7d1f48af32839dcb5/xnu/files/bsd/dev/annibale/annibale_sensors_ssc.inc)

## 验证与剩余依赖

- 协议宿主测试通过 ASan 和 UBSan。用例覆盖请求长度和缓冲区边界、QMI 返回状态、Protobuf 跨字段顺序、定长与打包三轴数据、空 SUID、截断包及非有限读数。
- 23G90 Wi-Fi 内核完成 90/90 个编译单元并链接。PLQ110 原厂 Android 的 IMU 枚举和注册表已核对。设备注册表留在本地目录，System03 沿用现有基底。
- 真机运动样本、CoreMotion 和自动横屏待验证。SSC 服务可先于传感器注册表出现。K90 实测通过 FastRPC 的传感器域加载注册表后才收到真实加速度样本。OnePlus 设备树确认 PLQ110 的 `SENSORS_STATICPD` 也使用 `reg=4` 和 `0x1004/0x80`、`0x1044/0x20` 两组 SMMU 流。接下来接入独立 FastRPC GLINK 通道、受限 DMA 映射和本机 registry 文件服务，然后复用 K90 的 HID/SPU 运动提供者。[K90 FastRPC 实测提交](https://github.com/iola1999/hackios-xnu-kernel/commit/832b78b) · [OnePlus Sun 设备树](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/dsp-devicetree/sun/sun-dsp.dtsi)
