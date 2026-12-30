<h1 align="center">esp-blood</h1>
<p align="center"><strong>用 Blood 编写 ESP32-S3 固件</strong></p>
<p align="center">
  <a href="https://github.com/esp-blood/esp-blood/blob/v0.1.0-alpha/README.zh_CN.md#运行第一个程序">快速开始</a> ·
  <a href="versions.lock">兼容版本</a> ·
  <a href="RELEASE_NOTES.md">版本说明</a> ·
  <a href="README.md">English</a>
</p>

用 [Blood](https://github.com/anomalyco/blood) 编写由 ESP32-S3 ROM 引导的裸机程序，
也可以将 Blood 库链接到现有的 ESP-IDF 组件。本仓库汇总了六个相关项目，并记录能配合使用的各仓库提交号。

> **v0.1.0-alpha · 仅提供源码**
> 裸机运行时只使用一个 Xtensa 核心（CPU0）。工具链安装脚本适用于搭载 Apple 芯片的 Mac。
> 接口和镜像格式仍可能变化。

## 运行第一个程序

[串口示例](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/tests/rt/hello/main.blood)
可以在 QEMU 中运行，无需开发板或 ESP-IDF。只需克隆 SDK 和命令行工具两个仓库。
准备好 Git、Bash、Xcode 命令行工具和 Homebrew，在空目录中执行以下命令。

```bash
set -eo pipefail
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-hal.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-tools.git
cd esp-hal
test "$(git -C ../esp-tools rev-parse HEAD)" = "$(cat tools.rev)"
```

在 `esp-hal` 目录按照 [SDK 安装与 QEMU 指南](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/README.zh_CN.md#在-qemu-中启动串口程序)继续操作。
首次安装会下载主机编译器和乐鑫工具，并构建 Xtensa 编译器。请预留数 GB 空间。

成功启动后，虚拟 UART0 会输出 `ESP-BLOOD S3 OK`。测试还会检查 CPU0 是否停在 `__returned`。
**此镜像仅供 QEMU 使用。** 将它写入设备的偏移地址 0 会覆盖引导程序。

## 选择仓库

| 目标 | 仓库 | 主要内容 |
| --- | --- | --- |
| 构建并运行固件镜像 | [esp-tools](https://github.com/esp-blood/esp-tools) | 用于构建、校验镜像和运行 QEMU 的 `esp` 命令 |
| 编写裸机程序 | [esp-hal](https://github.com/esp-blood/esp-hal) | ROM 启动、外设接口、内存分配、任务和回溯 |
| 核对寄存器地址和掩码 | [esp-pacs](https://github.com/esp-blood/esp-pacs) | ESP32-S3 寄存器映射、生成器和上游比对 |
| 在 ESP-IDF 中使用 Blood | [esp-idf](https://github.com/esp-blood/esp-idf) | 通过 CMake 导入 Blood 静态库和配套头文件的适配器 |
| 复用 SenseCAP Watcher 驱动 | [esp-bsp](https://github.com/esp-blood/esp-bsp) | 显示、触摸、音频、电源和板级镜像参数 |
| 了解完整应用 | [demos](https://github.com/esp-blood/demos) | Watcher 示例、RAM 诊断程序和真机测试记录 |

有关当前范围与后续计划，请查看 SDK 的[架构](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/architecture.md)、
[接口覆盖情况](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/parity.md)和[路线图](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/roadmap.md)。

## 复现兼容的版本组合

[versions.lock](versions.lock) 记录了各组件的完整 Git 提交号。
如需核对整个版本，请在完成 QEMU 指南后留在同一终端，从 `esp-hal` 目录继续操作。
将本仓库和其余四个项目克隆到 SDK 和工具所在的同级目录。

```bash
cd ..
for repo in esp-blood esp-pacs esp-idf esp-bsp demos; do
  git clone --branch v0.1.0-alpha "https://github.com/esp-blood/$repo.git"
done
cd esp-blood
esp run .github/check
esp run .github/check --workspace ..
```

两项检查均使用 Bash 和主机版 Blood 0.0.27 离线运行。
第一项检查中英文 README 和版本锁格式。第二项读取已提交的 Git 对象，
核对六个仓库的提交号、各自锁定的依赖版本及寄存器快照的 SHA-256 摘要，保留工作区原状。

## 关于项目

esp-blood 独立于乐鑫和 [esp-rs](https://github.com/esp-rs)。原创源码采用 [MIT OR Apache-2.0 双许可](LICENSE.md)。
另见[第三方声明](THIRD_PARTY.md)、[贡献指南](CONTRIBUTING.md)和[安全反馈](SECURITY.md)。
