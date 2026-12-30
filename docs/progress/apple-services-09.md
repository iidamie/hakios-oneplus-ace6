# Apple 服务 09 · FPFS 真机前收尾

目标为 Ace 6 PLQ110、iOS 26.6.2（23G90）和 System03 可写 APFS Data 卷。本轮在独立 `apple-services` 分支补齐分段回填的请求粒度、占位目录直属 vnode 撤销，以及跨轮次可重复运行的宿主回归。 [接口与兼容范围](../analysis/apfs-fpfs.md)

- 分段读取按 VM 页和 APFS 块的较大值请求缺失区间，保留非整页的文件尾。占位目标的区间导入校验 VM 页对齐。
- `REVOKE_CHILDREN` 的参数 `1` 返回首个忙成员。参数 `0` 撤销已经实例化的直属 vnode，并在撤销前复核目录代数与成员 inode。
- 统一回归入口通过新建的空 Data 镜像检查同步根、目录统计、普通文件及目录占位、全量和分段回填、可清理状态、计时与分类统计、空间回收，以及随机写入和孤儿清理。

## 宿主验证

- Clang 与 GCC 各通过 12 个场景，均启用 ASan 与 UBSan。新增断言覆盖 16 KiB 请求对齐、局部缺口、短尾、超长请求裁剪、非法对齐，以及占位目录枚举从游标恢复。
- 独立 `apfsck`（`1bd1c1c2140d13d1b6d2e03379316572bee70aa3`）通过 24 张镜像中的 22 张。两张保留包占位镜像遇到该检查器的 inline 解压大小限制。两张镜像从盘上只读核对了目录占位头、inode flags、数据流和已发布包内容。
- Direct Metal arm64e 内核完成 107 个编译单元的完整编译与链接。

在 Linux 或 WSL 的项目根目录运行。需要 Python 3、Clang 或 GCC、zlib 和 OpenSSL 开发库以及独立 `apfsck`。输出目录由脚本创建，每次运行使用新目录。

```sh
python3 -B hackios-xnu-kernel/common/tools/apfs/run-fpfs-tests.py \
  --cc clang --apfsck /path/to/apfsck .local/fpfs-clang
python3 -B hackios-xnu-kernel/common/tools/apfs/run-fpfs-tests.py \
  --cc gcc --apfsck /path/to/apfsck .local/fpfs-gcc
```

## 真机验收范围

XNU 对打开 vnode 的撤销、UBC 和 resolver 行为，以及 File Provider 的权限与实际调用顺序待真机验收。iCloud Drive 的同步、逐出和再次下载需要端到端确认。 [验收项](../analysis/apfs-fpfs.md#file-provider-真机验收项)
