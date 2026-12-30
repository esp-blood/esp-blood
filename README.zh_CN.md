<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood 电路水滴标志">
</p>
<h1 align="center">esp-blood</h1>
<p align="center"><strong>用 Blood 开发 ESP32-S3 裸机程序与 ESP-IDF 应用</strong></p>
<p align="center">
  <a href="docs/standalone.md">在 QEMU 启动</a> ·
  <a href="docs/build.md">ESP-IDF</a> ·
  <a href="docs/hal.md">原生 HAL</a> ·
  <a href="docs/watcher.md">Watcher BSP</a> ·
  <a href="https://github.com/esp-blood/demos">示例</a> ·
  <a href="docs/architecture.md">架构设计</a> ·
  <a href="docs/roadmap.md">路线图</a> ·
  <a href="README.md">English</a>
</p>

**esp-blood** 是面向乐鑫微控制器的实验性 [Blood 语言](https://github.com/anomalyco/blood) SDK。
你可以在 SenseCAP Watcher 或模拟的 ESP32-S3 上独立启动 Blood 程序，也可以把 Blood 静态库链接到已有的
[ESP-IDF](https://github.com/espressif/esp-idf) 和 FreeRTOS 应用中。

> **私有预览版。** 独立启动目标为 ESP32-S3 CPU0（Xtensa），尚未完成硬件版本认证。
> 其他芯片仍在[规划中](docs/parity.md)。

## 无需 ESP-IDF 启动 Blood 程序

在 Apple Silicon Mac 上[准备独立工具链](docs/standalone.md)，然后运行
[PAC 检查](docs/pac.md)和[启动测试](docs/rt.md)。

```bash
python3 tests/check-pac.py
python3 tests/check-rt.py
python3 tests/check-watcher-image.py
```

QEMU 从 ESP32-S3 片上 ROM 开始执行，从虚拟 Flash 加载 [esp-rt](esp-rt/esp32s3)
和 [Blood 入口](tests/rt/hello/main.blood)。测试核对 UART 输出 `ESP-BLOOD S3 OK`
和 CPU0 最终的程序计数器。示例镜像使用虚拟 Flash 零偏移地址，写入真实设备会覆盖引导程序。
请仅在 QEMU 中使用。

## 原生服务和 SenseCAP Watcher

[esp-println](docs/esp-println.md) 负责 UART0 格式化输出。
[esp-alloc](docs/esp-alloc.md) 管理调用方独占的片内 DRAM。
[esp-rtos](docs/esp-rtos.md) 在 CPU0 上协作调度最多 8 个任务。
[esp-backtrace](docs/esp-backtrace.md) 离线解析异常现场。
准备好主机和独立工具链后，运行[集成测试](docs/standalone.md#native-packages)。

```bash
python3 tests/check-packages.py host
python3 tests/check-packages.py esp32s3
python3 tests/esp-backtrace/check.py
```

[Watcher BSP](docs/watcher.md) 已接入 I2C0、PCA9535 扩展器、按键、滚轮、PWM 背光和
[SPI3 屏幕](docs/watcher-panel.md)。主机测试模拟寄存器，QEMU 板级测试验证滚轮解码和串口输出。
屏幕初始化需额外提供指定版本的本地数据源。[Watcher 镜像配置](docs/watcher-flash.md)
面向一台配备 32 MiB Flash 的 ESP32-S3 v0.2 设备。
[原生示例](https://github.com/esp-blood/demos/blob/main/docs/native.md)已在这台设备上从 Flash 启动，
显示界面并响应滚轮和按键。I2C1 轮询[触摸控制器](docs/watcher.md#capacitive-touch)。
BSP 还提供[电源状态与电池供电保持](docs/watcher.md#battery-and-system-power)、
[低音量播放](docs/watcher-audio.md)和按需执行的[麦克风电平检测](docs/watcher-mic.md)。
实物 PCB 版本未知。

[真机记录](https://github.com/esp-blood/demos/blob/3d6bbf34eb03aa5d06311b11f387ee7437bec96d/docs/watcher-validation.md)涵盖电池供电、双音提示和 RGB565 批量绘制。
独立 RAM 测试覆盖完整的 8 MiB PSRAM、麦克风电平和两个协作任务。
剩余验证工作见[验收清单](docs/qualification.md)。

## 不用开发板，先跑通一次回调

在 Apple Silicon Mac 上[准备 Blood 0.0.27 和 C 编译器](docs/build.md#prepare-a-clean-cache)，
然后在 SDK 根目录运行测试。

```bash
./tests/check-sdk.sh host
```

[ABI 测试](tests/abi)从 C 调用 Blood 导出的函数，再由 Blood 通过 `Echo` 服务回调 C，最后返回结果。
这项双向接口测试无需 ESP-IDF 或开发板。

```blood
extern service Echo {
    fn send(value: i32) -> i32 = "sdk_echo"
}

@export("roundtrip_echo")
pub fn echo(value: i32) -> i32 needs { Echo } {
    Echo.send(value)
}
```

## 构建 ESP32-S3 静态库

先按[构建指南](docs/build.md)安装目标工具链。引导脚本会构建固定版本的实验性编译器分支。
交叉编译使用乐鑫 LLVM 和 ESP-IDF 6.0.2 提供的 Xtensa 工具。

```bash
./tools/bootstrap-compiler.sh
source "$HOME/Library/Caches/esp-blood-dev/idf/env.sh"
./tests/check-sdk.sh esp32s3
out=$(mktemp -d)
./tools/build-library.sh esp32s3 roundtrip tests/abi "$out"
```

输出目录中会同时生成 `libroundtrip.a` 和 `roundtrip.h`。
通过 [CMake 集成模块](esp-idf/blood.cmake)把这对文件接入 IDF 组件。
所需的回调和目录布局见[完整接入示例](docs/build.md#link-an-idf-component)。

## ESP32-S3 原生 HAL

[硬件抽象层](docs/hal.md)用 Blood 实现了 76 个接口。两个 Xtensa 汇编函数负责实际的寄存器读写。

| 外设 | 当前范围 |
| --- | --- |
| [GPIO](docs/gpio-init.md) | 17 个默认和 9 个需显式确认的候选引脚的输入、上下拉、推挽和开漏输出配置 |
| [定时器](docs/timer.md) | TIMG1/T1、54 位快照和低 32 位回绕计时 |
| [I²C](docs/i2c.md) | I2C0 支持寄存器访问。I2C1 支持 100 和 400 kHz，单次寄存器事务最多读取 32 字节或写入 30 字节 |
| [SPI](docs/spi.md) | SPI2 模式 0、1 MHz、全双工，每次 CS0 有效期间传输 1 至 64 字节 |
| [SPI DMA](docs/spi-dma.md) | SPI2 全双工传输，片内 DRAM 对齐缓冲区 4 至 4,092 字节 |
| [QSPI](docs/qspi.md) | SPI3 单线或四线写入，支持 RGB565 纯色填充 |
| [I²S](docs/i2s.md) | I2S0 发送，16 kHz、16 位双声道，支持限时接收并检测电平 |
| [PSRAM](docs/psram-map.md) | 针对一种 S3 配置，支持 SPI1 探测与 CPU0 缓存映射，适配 8 MiB 八线 AP 内存 |
| [ADC](docs/adc.md) | ADC1 通道 0–9，单次采集 12 位原始值 |
| [RMT](docs/rmt.md) | TX0 每次最多发送 47 对脉冲 |
| [UART](docs/uart.md) | UART0 轮询收发、等待发送结束，可选 115200 8N1 初始化 |
| [PWM](docs/pwm.md) | 8 个 LEDC 通道、4 个定时器、10 位占空比 |
| [DMA](docs/dma.md) | GDMA 通道对 0，片内 DRAM 对齐复制 4 至 4,092 字节 |

[配置工具链路径](docs/hal.md#build-and-check)后，运行主机测试，检查两种链接方式，再构建精简静态库。

```bash
./tests/check-hal.sh host
./tests/check-hal.sh esp32s3
./tests/check-hal.sh native
out=$(mktemp -d)
./tools/build-hal.sh esp32s3 "$out" --native
```

[纯 Blood 调用示例](tests/hal/client/probe.blood)从应用入口链接到 GPIO 寄存器读取函数，
无需 IDF 或 libc 符号。[精简模式](docs/native-hal.md)适用于无需动态分配的调用。
应用必须独占所用的引脚和外设。SPI DMA、I²S 和内存复制共用 GDMA OUT0，必须串行使用。
示例仓库保留了单独的 ESP-IDF 版本作为对照。

## 仓库分工

| 仓库 | 内容 |
| --- | --- |
| [esp-blood](https://github.com/esp-blood/esp-blood) | 编译器准备、esp-pac、esp-rt、原生 HAL、运行时服务、BSP、CMake 集成和测试 |
| [demos](https://github.com/esp-blood/demos) | 应用示例、板级输入、固件检查和真机测试记录 |

[SenseCAP Watcher 示例](https://github.com/esp-blood/demos/tree/main/examples/watcher-native)
演示了 Blood 如何通过硬件服务完成绘图、输入循环和背光控制。
本项目独立开发，参考 [esp-rs](https://github.com/esp-rs) 的生态设计。
更多 ESP 芯片和组件的规划见[能力映射](docs/parity.md)。

[贡献指南](CONTRIBUTING.md) · [私有开发条款](LICENSE.md) · [许可证审查](docs/licensing.md)

符合条件的原创部分计划在完成审查并获得所有者批准后采用 MIT OR Apache-2.0 双许可。
