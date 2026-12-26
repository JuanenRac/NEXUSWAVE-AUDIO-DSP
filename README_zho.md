<!-- =============================================================================
NEXUSWAVE-AUDIO-DSP
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-AUDIO-DSP banner" width="100%">
</p>

# NEXUSWAVE-AUDIO-DSP

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <b>简体中文</b> |
  <a href="README_por.md">Português</a>
</p>

### 可复用的 DSP 算法与 MPX、RDS 引擎

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-functional-94a3b8.svg" alt="Maturity">
</p>

---

**现状：** 0.0.6 版本。已有首个生成原型：带导频和基本 RDS 的立体声 MPX，仅在 PC 仿真中测量过。尚未在真实硬件上做任何试验。

| | |
|---|---|
| 测试 | 75 (`ctest`, `unittest`) |

## 概述

NEXUSWAVE 是用于生成、处理、分发、监测和控制模拟调频广播的模块化平台，由节点、子系统和工具组成。它处理 MPX 基带信号，不产生也不放大射频。

节点共享的信号处理，与具体产品集成分离。以库的形式包含 MPX 引擎和 RDS 引擎，并带有测量信号的 Python 参考模型和分析工具。首个原型生成带基本 RDS 的立体声 MPX，仅经过仿真验证。 还包含节点发布的音频链状态模型及其 JSON 文本，并已对照服务器契约进行检查。还包含软件广播音频处理器（自动增益控制、三频段压缩器、前瞻峰值限幅器、电平表和命名配置；默认仅启用限幅器），仅在 PC 上用虚构信号验证过。RDS 引擎还接受一组台名（每个台名指定发送次数），并可在不翻转 A/B 标志的情况下更换 RadioText。有三种输入可以改变播出内容，在设置开启前全部关闭：基于 TCP 的部分 UECP、通过 TCP 或文件读取的“正在播放”文本行，以及节目时间表；引擎还能发送自由格式组并通告开放数据应用（docs/LIVE.md）。仅在 PC 上测试过；这里不进行任何发射。它还提供交通信息（TMC）和紧急警报（EWS），两者出厂时均为关闭，且未用任何接收机试过（docs/TMC_EWS.md）。紧急警报或测试在可配置的时间后自动结束（出厂 30 分钟，最长 1440 分钟，0 表示不限时），按已播出的组数计时；仅用 PC 上的测试验证，没有接收机。

## 界面截图

<p align="center">
  <img src="docs/screenshots/audio-dsp-measurements.png" alt="生成器写出的复合信号测量结果的前几行。PC 上的仿真：未在设备上测量。" width="100%">
</p>

<p align="center"><em>生成器写出的复合信号测量结果的前几行。PC 上的仿真：未在设备上测量。</em></p>

## 项目状态

🟢 已完成并验证 · 🟡 可用但有已知限制 · 🟠 部分完成或未验证 · 🔴 未完成

| 领域 | 状态 | 含义 |
|---|---|---|
| 软件 | 🟠 | 原型：带导频和基本 RDS 的立体声 MPX，音源采样率可为 44.1、48、88.2、96 kHz 或复合信号采样率。峰值限幅器为可选项，默认关闭。尚无完整 RDS。 |
| 测试 | 🟠 | 单元测试和基于合成信号的自动测量；尚未使用第三方接收机或仪器。 |
| 硬件 | 🔴 | 尚未在真实硬件上运行。 |
| 文档 | 🟠 | 八种语言的 README，以及处理链、电平、接口和仿真测量的说明。 |

## 功能

- 无平台依赖的可移植 C++17 核心
- 由 44.1、48、88.2、96 kHz 或复合信号采样率的音源生成带 19 kHz 导频和 RDS（项目唯一的 RDS 引擎：0A、2A、4A、14A 和 14B 组，仅在设置通过校验后发送，完整基本字符集）的立体声 MPX，另有可选的峰值限幅器，默认关闭
- 测量导频与分离度并回读 RDS 的 Python 分析工具

## 架构

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - 架构" width="100%">
</p>

主要组成部分: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## 仓库结构

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - 仓库结构" width="100%">
</p>

## 快速开始

克隆仓库后运行检查和测试（需要 Python 3.11 或更高版本；其他工具取决于仓库所用语言）：

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## 基本规则

- 本仓库内容未在真实硬件上验证；结果来自文档、测试或模拟器。
- 关键保护由物理电路或独立控制器实现，任何角色或命令都不能取代；每个节点保持本地自治。
- 台架试验请使用假负载或不接射频级，并遵守所在国家的法律。

## 相关仓库

**NEXUSWAVE** 由相互独立的仓库组成。每个仓库有自己的版本、测试和 README，完整列表如下：

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - NEXUSWAVE 的文档、品牌与 README 生成器
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - NEXUSWAVE 的共享契约、模型与模式
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - NEXUSWAVE 带版本的 HTTP、WebSocket 与 MQTT 契约
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - NEXUSWAVE API 的客户端库
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - NEXUSWAVE 的模拟器、一致性向量与测试台
* **NEXUSWAVE-AUDIO-DSP** (本仓库) - 可复用的 DSP 算法与 MPX、RDS 引擎
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - NEXUSWAVE 节点的通用嵌入式软件
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - IP 音频到立体声 MPX 与 RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - RDS 生成节点
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - 音频处理与音源冗余节点
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - 音频、MPX 与 RDS 监测分析节点
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - 发射机遥测、告警与授权控制
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - NEXUSWAVE 的 API 服务器
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - 传输、发现与安全通信
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - 服务器的遥测与告警服务
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - 共享网页组件与设计规则
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - NEXUSWAVE 网页控制台
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - 本地操作触摸屏
* **[NEXUSWAVE-HMI-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-HMI-NETWORK)** - 用于工作台或墙面的独立面板：10.1 英寸 ESP32-P4 触摸屏，可单独运行，通过以太网或 Wi-Fi 连接服务器。
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - 电子、结构与模拟 MPX 链路
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - 测试、诊断与维护工具
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - 在计算机上安装和更新 NEXUSWAVE
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Android 远程操作与监控
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - 在 iPhone 上远程操作和监控
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Wear OS 手表上的状态与告警

## 👤 作者

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 许可证

GPL-3.0-or-later。见 [LICENSE](LICENSE)。复用第三方代码前请检查其许可证。
