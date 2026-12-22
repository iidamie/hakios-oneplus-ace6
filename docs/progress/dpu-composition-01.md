# dpu-composition-01 · RGB 前景合成

PLQ110 已有双 VIG 和 DMA 多图层路径。此前 `l10r` 前景在写入 DPU 的暂存槽时逐像素转换为 BGRA8888。OnePlus SM8750 的格式表确认 DMA 平面支持线性 ARGB2101010，其 B、G、R、A 分量顺序与 `l10r` 相同。Linux DRM/MSM 的 SM8750 目录确认 DMA0/1 的管线，SSPP 格式写入函数也使用第 14 位选择 DX 格式。[OnePlus 格式表](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/display-drivers/msm/sde/sde_formats.c) · [OnePlus 平面格式能力](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750/blob/b8d60e4ca773ae7ffcfa62fe9611f2454561b556/vendor/qcom/opensource/display-drivers/msm/sde/sde_hw_catalog_format.h) · [Linux SM8750 目录](https://github.com/torvalds/linux/blob/c912c0c963de8cfd561de2f7711a06eb3a623f6c/drivers/gpu/drm/msm/disp/dpu1/catalog/dpu_12_0_sm8750.h) · [Linux SSPP 格式寄存器](https://github.com/torvalds/linux/blob/c912c0c963de8cfd561de2f7711a06eb3a623f6c/drivers/gpu/drm/msm/disp/dpu1/dpu_hw_sspp.c)

- 在 `fb_flip=4 fb_dpu_rgb10=1` 下，全部已提升的前景都是 `l10r` 且整个前景能放入暂存槽时，DMA0/1 直接按 10 位格式读取。空间不足或混入 BGRA 时继续使用原有合成路径。像素格式变化会与同一笔 CTL 更新提交，诊断取图和交还用的 BGRA 平坦化会按实际前景格式转换。
- 单个前景尺寸与源裁剪尺寸相同，且横向无需透明填充时，各工作线程直接调用多行复制入口。源和目标行距一致时可合并连续复制，行距不同时按行复制。每个线程写入自己的区域，保持原有帧所有权与锁存顺序。
- 真机已有 BGRA 单层及 NV12 双层采样证据。本轮未启动 PLQ110。10 位合成暂时保留显式开关，像素和透明度实测仍待验收。现有桌面日志没有独立 10 位前景样本，暂不估算桌面收益。

开发快照通过 Clang 与 GCC 的 DPU 宿主回归及 ASan 和 UBSan，覆盖 DMA 两侧、10/8 位格式切换、混合输入、超出暂存槽容量、捕获及交还。开发内核构建通过 84/84 个单元。随后将改动合入主分支，本次合并按要求跳过验证，原生 10 位前景继续通过显式开关启用。
