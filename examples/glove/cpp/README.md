# QnBot SDK C++ 示例

`src/` 目录存放可以直接运行的示例源码，不存放 SDK 自身的实现代码。

本目录提供可直接构建的 C++ 客户示例，覆盖设备发现、手套姿态、IMU 角速度与加速度、
目标手输出、运行模式、触觉反馈以及采集与标定。
可运行的示例源码统一位于 `src/` 目录。

## 准备工作

- CMake 3.16 或更高版本；
- 支持 C++17 的编译器；`async_runtime` 需要 C++20；
- 当前操作系统和 CPU 架构匹配的 QnBot C++ SDK/Glove 交付包；
- 目标手输出示例所需的算法包。

从 [GitHub Releases](https://github.com/qnbot-technology/qnbot-sdk/releases) 下载当前平台的
SDK/Glove 交付包。需要目标手输出时，先安装 QnBot CLI 0.2.0，或产品交付说明指定的
兼容版本。

macOS 或 Linux：

```bash
curl -fsSL https://get.qnbot.com/cli | bash
```

Windows PowerShell：

```powershell
irm https://get.qnbot.com/cli.ps1 | iex
```

使用 CLI 安装产品交付的算法包：

```bash
qnbot --version
qnbot algorithm install ./package.zip
qnbot algorithm list
```

`package.zip` 必须与当前操作系统、CPU 架构和 SDK 版本匹配。

## 构建

将 `/path/to/qnbot` 替换为解压后的 SDK CMake package 路径：

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/path/to/qnbot
cmake --build build --config Release
```

多配置生成器的可执行文件通常位于 `build/Release/`，单配置 Ninja 通常位于 `build/`。

## 无硬件设备选择示例

完成构建后直接运行：

```bash
./build/device_selection
```

无需连接手套、安装算法包或传入参数。程序配置 `primary` 左右手和 `backup` 左手，
分别输出三次成功选择得到的 `source_id`，接着输出 `expected ambiguity: name=primary`
和 `expected ambiguity: side=left`，最后输出 `device selection complete` 并退出。
这些歧义提示是预期结果，不表示运行失败。

## 快速运行

连接一只受支持的手套后运行：

```bash
./build/quick_start
```

该示例无需参数，也不加载算法包。SDK 会自动发现唯一连接的手套并持续输出姿态；按
`Ctrl+C` 停止。前台 `run_forever` 示例使用进程默认的 `Ctrl+C` 终止，不会执行
`glove.close()`，也不保证落盘完整日志；需要有序停止并刷盘时请参考 `background_runtime`。
没有发现手套或同时发现多只手套时，先运行 `discover_gloves`，再使用支持显式设备参数的示例。

## 示例列表

| 示例 | C++ 标准 | 是否需要手套 | 是否需要目标手算法包 | 用途 |
| --- | --- | --- | --- | --- |
| `device_selection` | C++17 | 否 | 否 | 按名称和左右手选择三台外部输入设备，观察歧义提示 |
| `discover_gloves` | C++17 | 是 | 否 | 查看当前可用手套 |
| `device_info` | C++17 | 是 | 否 | 读取手套设备信息和连接类型 |
| `external_input_run_background` | C++17 | 否 | 是 | 由应用提供手套帧，SDK 在后台运行 |
| `external_input_manual_update` | C++17 | 否 | 是 | 由应用提供手套帧，并由应用手动更新 |
| `skeleton` | C++17 | 是 | 否 | 读取手部骨骼数据 |
| `subscription_config` | C++17 | 是 | 否 | 选择最新值或有界 FIFO，并限制订阅交付频率 |
| `algorithm_configuration` | C++17 | 是 | 是 | 使用骨长配置、算法参数覆盖文件或离线标定档案 |
| `quick_start` | C++17 | 是 | 否 | 零参数读取单只手套姿态 |
| `time_sync` | C++17 | 是 | 否 | 在后台运行并定期使用外部时间源提供的 Unix 毫秒时间同步 Glove 时钟后读取姿态 |
| `imu` | C++17 | 是 | 否 | 读取角速度（rad/s）与加速度（m/s²） |
| `emf` | C++17 | 是，手套 | 否 | 读取设备上报的原始位姿（SDK 处理前，手部及可选腕部） |
| `manual_runtime` | C++17 | 是 | 是 | 由应用控制每次更新 |
| `foreground_runtime` | C++17 | 是 | 是 | 在当前线程持续运行 |
| `background_runtime` | C++17 | 是 | 是 | 在后台运行并主动停止 |
| `async_runtime` | C++20 | 是 | 是 | 使用 coroutine 异步读取输出 |
| `debug_trace` | C++17 | 是 | 是 | 生成诊断日志 |
| `multiple_outputs` | C++17 | 是 | 是 | 从一只手套读取多路目标输出 |
| `device_lifecycle` | C++17 | 是，两只 | 否 | 多只手套的独立启停：停止、重启其中一只，其他手套继续输出 |
| `haptics` | C++17 | 是 | 否 | 设置并清除触觉反馈 |
| `host_capture_calibration` | C++17 | 是，两只 | 否，可选目标包 | 完成左右手采集并保存、应用标定结果 |
| `capture_quality` | C++17 | 是 | 否 | 独立检查当前动作质量 |
| `pressure` | C++17 | 是，HMP-MX | 否 | 读取整帧压力摘要和所选点 |

两个 external input 示例都需要显式提供 `--package-id`，并在终端提示期间持续推帧；需要应用接管提示时加 `--capture-interaction external`。默认 `AUTO_TERMINAL` 在阶段准备时输入 `y` 开始，可选阶段输入 `n` 跳过；`passed`、`unavailable`、`error` 显示真实结果后自动接受，`rejected` 等待 `r/y`。`CaptureConfig.terminal_collection_timeout_ms` 默认为 `10000`，设为 `0` 可关闭终端采集计时。

## 常用命令

无需连接手套的示例：

```bash
./build/device_selection
./build/external_input_run_background --package-id <package-id>
./build/external_input_manual_update --package-id <package-id>
```

真实手套：

```bash
./build/discover_gloves
./build/skeleton --port /dev/ttyUSB0 --side left
./build/quick_start
./build/time_sync
./build/imu --port /dev/ttyUSB0 --side left
./build/manual_runtime --port /dev/ttyUSB0 --side left --package-id <package-id> --updates 100
./build/foreground_runtime --port /dev/ttyUSB0 --side left --package-id <package-id>
./build/background_runtime --port /dev/ttyUSB0 --side left --package-id <package-id> --seconds 10
./build/async_runtime --port /dev/ttyUSB0 --side left --package-id <package-id> --samples 10
./build/debug_trace --port /dev/ttyUSB0 --side left --package-id <package-id> --detail full --sample-rate 10
./build/multiple_outputs --port /dev/ttyUSB0 --side left --package-id <package-id>
./build/device_lifecycle --left-port /dev/ttyUSB0 --right-port /dev/ttyUSB1 --updates 10
./build/haptics --port /dev/ttyUSB0 --side left --hold 1
./build/host_capture_calibration --package-id <package-id>
```

`async_runtime` 持续打印收到的目标关节输出；完成指定样本后停止并释放资源。后台运行提前失败时，示例输出错误并退出，不再等待下一条数据；暂时没有数据时仍继续等待。读取或处理输出失败时也会完成清理。

`time_sync` 使用后台运行模式，每隔 1 秒重新获取一次外部时间源的 Unix 毫秒时间戳并调用
`glove.sync_time(reference_time_ms)`。传入参数的单位是毫秒，不是纳秒；按 `Ctrl+C` 停止。

`host_capture_calibration` 不传包参数时使用内置骨骼，无需另外安装算法包：

```bash
./build/host_capture_calibration
```

`host_capture_calibration` 可同时接收多个包，完成左右手采集后选择一个已配置 target，保存并
应用标定结果：

```bash
./build/host_capture_calibration \
  --package-id <package-id-1> \
  --package-id <package-id-2>
```

程序会分别选择左右手设备，并查询当前设备的采集计划是否已有兼容、可复用的已保存采集
数据。需要忽略这些可复用数据并重新采集时增加 `--force`。只标定 SDK 内置 Skeleton 时
使用固定 ID：

正式采集在阶段激活后立即收集完整帧。收满当前阶段窗口后，SDK 冻结数据并完成内部质量检测，再显示确认提示；`confirm` 接受已经冻结的窗口。示例对 `passed` 显示确认提示，对 `rejected` 显示原因后调用 `retry`，对 `unavailable` / `error` 明确提示未检测或检测失败后确认当前冻结窗口，不会把这两种结果显示成通过。生产应用也可以在 `rejected` 时调用同一个 `confirm` 接受该窗口；SDK 会保留 `rejected` 结果和用户接受事实。实时位姿读取持续保留当前上报值。

```bash
./build/host_capture_calibration \
  --package-id qnbot_hand.dynamic_openxr_hand
```

使用多配置生成器时，将命令中的 `./build/` 替换为 `./build/Release/`。

## 参数与配置

常用命令见上文。参数含义、订阅交付配置、骨长与算法参数配置见[C++ SDK 配置参考](https://docs.qnbot.com/zh-CN/docs/vetra-glove-pro/sdk/cpp/latest/configuration-reference)。
需要目标手输出时，先安装配套算法包；缺少标定时按终端提示完成动作，完成后开始输出目标关节结果。

## 常见问题

- CMake 找不到 `qnbot_glove`：确认 `CMAKE_PREFIX_PATH` 指向匹配的 SDK 包。
- 找不到手套：确认设备连接、串口未被占用，先运行 `discover_gloves`。
- 找不到算法包：通过 CLI 安装匹配的产品算法包，并检查 `--package-id`。
- 没有目标手输出：按终端提示完成标定；外部输入示例在标定期间持续推帧。
- 终端提示不可用：在交互式终端运行，或在自有应用中改用外部采集交互模式（`external`）接管确认。

## 有线和无线共用示例

USB 直连、Receiver 无线和左右手混合连接使用同一套配置。查看设备：

```bash
./build/discover_gloves
./build/device_info --side left
./build/device_info --side right
```

`device_info` 输出 SN、手别、型号、固件和 `transport_type`；`device_lifecycle` 演示两只手套独立启停，参数见上面的常用命令。

## 多路 IMU 与原始位姿（EMF）

使用直接提供物理向量的配套 SDK。Pro 和 Nano 通过 USB 串口读取姿态 JSON 中的 IMU。无线连接需使用支持同手姿态与 IMU 组合输出的固件，将 `--port` 指向 Receiver，并用 `--side` 选择手套。

每个传感器显示 `angular_velocity_rad_s`（rad/s）和 `acceleration_mps2`（m/s²），并输出可选的磁力计 `magnetometer`（uT）。读数仅经过单位换算，保留传感器噪声和偏差。`valid` 仅作为有效性参考；即使 `valid=false`，本帧上报的向量仍保留，只有未上报的向量显示为 `none`，零值显示为数值。

磁力计的 `valid` 与三轴是否存在分别显示：完整三轴即使标记为无效也显示实际 uT 数值（含零）；三轴不完整显示为空，不补零。加速度、角速度和磁力计各自缺失不遮蔽其他读数。

示例同时订阅手部和腕部位姿，分别显示 fresh/held、`timestamp_ms` 和 `received_ms`，腕部 `position_m` 使用米、`quaternion_xyzw` 按 x/y/z/w 排列。`emf` 通过只读 `emf()` 通道读取设备上报的原始位姿（SDK 处理前，`GlovePose` 含手部及可选腕部）；`emf()` 不限制手套型号；设备未上报的分量保持缺失，尚无位姿时不产生样本。

```bash
./build/imu --port /dev/your-glove --side left
./build/emf --port /dev/your-glove --side right
```

## 独立动作质量检查

连接手套或 Receiver 后运行：

```bash
./build/capture_quality --port /dev/your-glove --side left --stage open
```

`--stage` 支持 close、open、mcp90、mcp90_pip90、pinch_first、pinch_middle、pinch_ring、pinch_little，默认 open。按提示先完成 close，再完成所选动作；程序收齐 30 帧后输出 `accepted`、建议及中英文原因。
