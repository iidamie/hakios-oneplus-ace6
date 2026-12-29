# Wi-Fi 日志遥测

遥测使用现有 Wi-Fi 和标准 TCP 连接。手机主动连接显式配置的电脑 IPv4 地址及端口。采集工具位于 `tools/telemetry/`，内核接口定义位于 `hackios-xnu-kernel/xnu26/files/bsd/sys/ace6_log.h`。

## 电脑接收端

在未跟踪的本地目录生成配对文件。接收地址使用手机能够访问的电脑局域网地址。下面的文件路径和地址需按本地网络配置。

```bash
python3 tools/telemetry/receiver.py pair .local/telemetry.token
python3 tools/telemetry/receiver.py receive --bind 192.168.1.2 --port 39426 \
  --token-file .local/telemetry.token --database .local/charging.sqlite
```

配对文件用于接收端校验本次配置。协议采用局域网明文 TCP，CRC32 用于发现记录损坏。日志、配对文件及接收数据库保存在本地。接收端绑定指定地址，端口访问范围由主机网络配置管理。

## 设备端构建及配置

使用本地已核对的 iOS SDK、Clang 和 Darwin linker。

```bash
python3 tools/telemetry/build.py --cc /path/to/clang --sdk /path/to/iPhoneOS.sdk \
  --linker /path/to/ld --output .local/ace6-telemetry --record .local/telemetry-build.json
```

在已有辅助 APFS 的解包目录执行安装。安装器保留其他 launchd 任务，添加 root 采集服务、可执行文件和配对配置。随后按既有辅助 APFS 流程打包及逐文件读回核对，并替换 XNUP 中的内核与辅助卷条目。设备启动参数沿用对应验收基线。

```bash
python3 tools/telemetry/install.py --aux-tree .local/aux \
  --agent .local/ace6-telemetry --receiver 192.168.1.2 --port 39426 \
  --token-file .local/telemetry.token
```

采集服务以 `/hakios/sbin/ace6-telemetry` 启动，配对文件为 `/hakios/etc/ace6-telemetry.token`，缓存为 `/private/var/tmp/ace6-telemetry.spool`。更换启动后上一会话保留为 `.previous`。每份缓存大小为 8,392,704 字节，包含 4096 字节文件头和 8192 个 1024 字节槽位。

采集间隔为 250 ms，每秒额外采样一次 IORegistry。网络发送与采集各用一个用户态线程。记录发送前先同步本地缓存，接收端提交 SQLite 事务后再应答。网络失败按 1、2、4、8、16 秒间隔重连。缓存满后覆盖最旧槽位，接收及导出过程显示序号缺口。

## 导出

```bash
python3 tools/telemetry/receiver.py export --database .local/charging.sqlite --output .local/export
```

每个会话生成 `.log` 和 `.jsonl`。文本日志保留 loader 字节顺序，JSONL 同时包含时间戳、电池状态和缺口。单调时钟用于会话内关联事件。

手机重新连接电脑后，也可用现有文件取回流程导出缓存，补充到同一数据库。

```bash
python3 tools/telemetry/receiver.py import-journal .local/ace6-telemetry.spool \
  --database .local/charging.sqlite
```

## 宿主回归

```bash
python3 tools/telemetry/build.py --sanitize --output /tmp/ace6-telemetry \
  --record .local/telemetry-host-build.json
python3 tools/telemetry/test-telemetry.py /tmp/ace6-telemetry
cc -std=c11 -pthread -fsanitize=address,undefined tools/telemetry/test-journal.c \
  tools/telemetry/journal.c -lz -o /tmp/test-ace6-journal
/tmp/test-ace6-journal
cc -std=c11 -fsanitize=address,undefined hackios-xnu-kernel/devices/ace6/test-log-stream.c \
  -o /tmp/test-ace6-log
/tmp/test-ace6-log
```

PLQ110、23G90 已验证首次连接、换接充电器和电脑接收进程重启续传。手机断网恢复、采集进程重启、离线缓存导入、休眠连续性及最终退出日志仍待补验。启动高输出阶段的源日志覆盖与缓存序号连续性分别记录，分析时应核对 JSONL 中的 `loader_gap` 和 `journal_gap`。当前结果见[battery-54](../progress/battery-54.md)。
