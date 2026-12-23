# PLQ110 手电筒 · torch-01

K90 已验证手电筒开关和亮度分档。Ace 6 原厂系统的 LED class 设备和合并设备树确认了 PM8550 SPMI slave 1 的闪光灯模块。相机节点引用 torch 通道 0、3 和对称开关 `led:switch_0`。两路额定上限均为 500 mA，电流步进为 12.5 mA。OnePlus 驱动按通道数均分开关组的请求电流。[K90 手电筒验证](https://github.com/iola1999/hackios-redmi-k90-annibale/blob/e14f98f9464aef0e545b93202c2560fc5ec3c012/docs/progress/2026-10-26-torch-and-haptics.md) · [OnePlus Ace 6 LED 驱动](https://github.com/OnePlusOSS/android_kernel_oneplus_sm8750/blob/affd9c73e846c6a0e4c8d564f5baedd448a65570/drivers/leds/leds-qti-flash.c)

内核沿用 K90 的 32 位亮度接口，0 表示关闭，1000 表示本轮设定的 125 mA 总上限。两路使用相同档位，亮灯期间调档只写电流寄存器。驱动验明模块身份和 SPMI 归属，通过 PM8550 温度告警、LED 故障位、电池温度和 30 秒计时保护关灯。关灯确认后恢复进灯前的寄存器设置。五指返回在停核前确认设备已释放。

23G90 的控制中心路径沿用 FigFlashlight 的设备与流模型。桥接根据本地 CMCapture 符号和调用指令核对了设备可用性、注册、取流和释放的消息签名，并按框架 UUID 和手电筒调用点限定生效范围。兼容库由辅助卷提供。候选通过 `torch=3` 开启手电筒。

## 验证

- 宿主回归通过 ASan 和 UBSan。覆盖各档位的电流上限、双路调光、部分写入后回滚、关灯读回失败后的重试、已有通道占用和温度告警拒绝点亮。
- 启用正式 Wi-Fi 源码的 23G90 内核编译并链接 89 个编译单元。候选复用 System03、Boot、Stage1 和 Wi-Fi，构建开关为 `--torch`，定时返回为 `loader_return_after=0`。
- arm64e 桥接库编译及签名成功。重新提取辅助卷和读取 XNUP 后核对了桥接库、服务注册、其余文件和实际启动参数。
- 待 PLQ110 真机验收控制中心显示、两路亮度、连续调档、超时关灯与亮灯期间五指返回。同期检查按键、触感和 Wi-Fi 回归。
