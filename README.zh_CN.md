<h1 align="center">esp-blood</h1>
<p align="center"><strong>用 Blood 编写 ESP32 固件</strong></p>
<p align="center">
  <a href="https://github.com/esp-blood/esp-hal#boot-a-console-program-in-qemu">快速开始</a> ·
  <a href="versions.lock">兼容版本</a> ·
  <a href="RELEASE_NOTES.md">版本说明</a> ·
  <a href="README.md">English</a>
</p>

用 [Blood](https://github.com/anomalyco/blood) 为 ESP32-S3 构建独立运行的程序，也可以在现有 ESP-IDF 项目中调用 Blood 函数。这里汇总实现和验证这两条路径的六个仓库。

> **v0.1.0-alpha · 私有源码预览版**
>
> 首个支持目标为 **ESP32-S3 · Xtensa CPU0**。原生工具链运行在搭载 Apple 芯片的 Mac 上。接口和镜像格式仍可能变化。

## 运行第一个程序

准备好 Git、Bash 和 Blood 0.0.27 宿主机编译器。克隆 SDK 后，将 [esp-tools](https://github.com/esp-blood/esp-tools) 切换到 `esp-hal/tools.rev` 指定的版本。将其 `bin` 目录加入 `PATH`，再从 SDK 根目录运行检查。

```bash
git clone https://github.com/esp-blood/esp-hal.git
git clone https://github.com/esp-blood/esp-tools.git
git -C esp-tools checkout --detach "$(cat esp-hal/tools.rev)"
export PATH="$PWD/esp-tools/bin:$PATH"
cd esp-hal
esp run tools/ci/check
```

这项检查会核对寄存器快照与外部函数声明。接着按照 [QEMU 指南](https://github.com/esp-blood/esp-hal#boot-a-console-program-in-qemu) 启动[串口示例](https://github.com/esp-blood/esp-hal/tree/main/tests/rt/hello)，观察 UART0 是否输出 `ESP-BLOOD S3 OK`。整个过程无需安装 ESP-IDF 或连接设备。

## 选择仓库

| 我想做什么 | 仓库 | 主要内容 |
| --- | --- | --- |
| 构建、校验或运行固件镜像 | [esp-tools](https://github.com/esp-blood/esp-tools) | Blood 命令行工具、镜像打包和 QEMU 检查 |
| 从 ROM 启动程序或驱动片上外设 | [esp-hal](https://github.com/esp-blood/esp-hal) | 硬件抽象层、启动、内存分配、调度、串口输出和回溯 |
| 核对寄存器地址和掩码 | [esp-pacs](https://github.com/esp-blood/esp-pacs) | 寄存器映射、生成器和上游比对 |
| 将 Blood 接入 ESP-IDF 项目 | [esp-idf](https://github.com/esp-blood/esp-idf) | 可选的 CMake 适配器，用于导入静态库和配套头文件 |
| 复用特定设备的驱动 | [esp-bsp](https://github.com/esp-blood/esp-bsp) | 硬件配置、驱动及镜像参数 |
| 构建完整应用 | [demos](https://github.com/esp-blood/demos) | 示例、集成测试和真机观察记录 |

## 复现兼容的版本组合

将另外六个仓库与本仓库放在同一父目录下。[版本锁](versions.lock)记录了各仓库的完整 Git 提交号。在本仓库根目录使用锁定版本的 `esp-tools`，先检查指南和版本锁格式，再离线核对依赖关系。

```bash
esp run .github/check
esp run .github/check --workspace ..
```

安装好 `esp` 后，第一条命令无需访问其他仓库就能检查双语指南和版本锁格式。第二条命令只读取已提交的 Git 对象，保留工作区原状，核对各个提交号、使用方锁定的依赖版本（包括 `esp-hal/tools.rev`）以及寄存器快照的 SHA-256 摘要。选择目标前请查看[架构](https://github.com/esp-blood/esp-hal/blob/main/docs/architecture.md)、[能力覆盖](https://github.com/esp-blood/esp-hal/blob/main/docs/parity.md)和[路线图](https://github.com/esp-blood/esp-hal/blob/main/docs/roadmap.md)。

## 关于项目

这是独立于乐鑫和 [esp-rs](https://github.com/esp-rs) 的社区项目。原创源码拟采用 `MIT OR Apache-2.0` 双许可，当前仍适用[私有条款](LICENSE.md)。另见[致谢](THIRD_PARTY.md)、[贡献指南](CONTRIBUTING.md)和[安全反馈](SECURITY.md)。
