<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood 电路水滴标志">
</p>
<h1 align="center">esp-blood</h1>
<p align="center"><strong>用 Blood 编写 ESP32 应用逻辑，链接到 ESP-IDF 工程。</strong></p>
<p align="center">
  <a href="docs/build.md">快速开始</a> ·
  <a href="https://github.com/esp-blood/demos">示例</a> ·
  <a href="docs/architecture.md">架构设计</a> ·
  <a href="docs/roadmap.md">路线图</a> ·
  <a href="README.md">English</a>
</p>

**esp-blood** 是面向乐鑫微控制器的实验性 [Blood 语言](https://github.com/anomalyco/blood) SDK。
它将 Blood 包编译为静态库，同时生成配套的 C 头文件。
已有的 [ESP-IDF](https://github.com/espressif/esp-idf) 工程可以继续使用原有驱动、FreeRTOS 任务和构建系统。

> **私有预览版。** 首个交叉编译目标为 ESP32-S3（Xtensa），真机测试尚未完成。
> 其他芯片和裸机支持仍在[规划中](docs/parity.md)。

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

## ESP32-S3 原生 GPIO

[原生 GPIO 驱动](docs/gpio.md)读取已配置的输入引脚，也能置位和清零输出锁存器。
Blood 选择寄存器和位掩码，两个 Xtensa 汇编函数负责读写内存。
主机测试使用模拟寄存器。目标检查链接打包后的驱动，不依赖 ESP-IDF 的 GPIO 驱动。
引脚初始化、板级验证和裸机启动仍待完成。

```bash
./tests/check-hal.sh host
source "$HOME/Library/Caches/esp-blood-dev/idf/env.sh"
./tests/check-hal.sh esp32s3
out=$(mktemp -d)
./tools/build-hal.sh esp32s3 "$out"
```

## 仓库分工

| 仓库 | 内容 |
| --- | --- |
| [esp-blood](https://github.com/esp-blood/esp-blood) | 编译器准备、原生 GPIO、静态库构建、CMake 集成和 ABI 测试 |
| [demos](https://github.com/esp-blood/demos) | 应用示例、板级输入、固件检查和真机测试记录 |

[SenseCAP Watcher 示例](https://github.com/esp-blood/demos/tree/main/examples/watcher)
演示了 Blood 如何通过硬件服务完成绘图、输入循环和背光控制。
本项目独立开发，参考 [esp-rs](https://github.com/esp-rs) 的生态设计。
更多 ESP 芯片和组件的规划见[能力映射](docs/parity.md)。

[贡献指南](CONTRIBUTING.md) · [私有开发条款](LICENSE.md) · [许可证审查](docs/licensing.md)

符合条件的原创部分计划在完成审查并获得所有者批准后采用 MIT OR Apache-2.0 双许可。
