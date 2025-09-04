# 🚿 ESP32 智能沐浴系统
## Intelligent Shower Control System based on ESP32

[![PlatformIO](https://img.shields.io/badge/PlatformIO-Ready-orange)](https://platformio.org/)
[![ESP32](https://img.shields.io/badge/ESP32-Compatible-blue)](https://www.espressif.com/en/products/socs/esp32)
[![Arduino Framework](https://img.shields.io/badge/Arduino-Framework-teal)](https://arduino.cc/)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)

> 基于ESP32微控制器的智能沐浴液体控制系统，支持洗发水和沐浴露两种模式的自动化功率控制，采用单泵+磁力阀门的简化设计方案。

---

## 📋 目录

- [项目概述](#-项目概述)
- [主要特性](#-主要特性)
- [系统架构](#-系统架构)
- [硬件要求](#-硬件要求)
- [快速开始](#-快速开始)
- [项目结构](#-项目结构)
- [使用说明](#-使用说明)
- [技术规格](#-技术规格)
- [开发指南](#-开发指南)
- [测试验证](#-测试验证)
- [故障排除](#-故障排除)
- [贡献指南](#-贡献指南)

---

## 🎯 项目概述

ESP32智能沐浴系统是一个基于物联网技术的智能家居解决方案，专门设计用于自动化控制沐浴液体的配比和输出功率。系统采用ESP32-WROOM-32作为主控制器，实现了精确的PWM控制和智能的用户交互。

### 核心优势

- **🔧 硬件简化**: 单泵+磁力阀门设计，降低成本和复杂度
- **⚡ 精确控制**: 1kHz PWM频率，8位精度控制
- **🧠 智能响应**: 100ms防抖处理，<150ms系统响应时间
- **💡 易于维护**: 172行精简代码，详细中文注释
- **🔒 安全可靠**: 防水按键设计，12V磁力阀门控制

---

## ✨ 主要特性

### 🚰 双模式液体控制
- **洗发水模式**: 80%功率运行，适合温和清洁
- **沐浴露模式**: 100%功率运行，适合强力清洁
- **待机模式**: 所有设备关闭，节能状态

### 🎛️ 硬件控制接口
- **防水按键**: 支持两个独立按钮，内置防抖处理
- **PWM控制**: 1kHz频率，0-255范围精确控制
- **阀门管理**: 12V磁力阀门自动开关
- **调试接口**: 9600波特率串口通信

### 🛡️ 安全保护机制
- **按键防抖**: 100ms延时消除机械抖动
- **状态同步**: 实时模式切换和设备控制
- **错误处理**: 按钮冲突检测和安全模式

---

## 🏗️ 系统架构

```mermaid
graph TB
    subgraph "用户交互层"
        A1[洗发水按钮<br/>GPIO19]
        A2[沐浴露按钮<br/>GPIO22]
    end
    
    subgraph "控制处理层"
        B1[ESP32主控制器<br/>Arduino框架]
        B2[按键防抖处理<br/>100ms延时]
        B3[模式状态机<br/>OFF/SHAMPOO/SOAP]
    end
    
    subgraph "硬件执行层"
        C1[PWM控制器<br/>1kHz, 8位精度]
        C2[水泵驱动<br/>GPIO14]
        C3[磁力阀门<br/>GPIO15]
    end
    
    subgraph "物理设备层"
        D1[12V水泵<br/>可变功率]
        D2[12V磁力阀门<br/>开关控制]
        D3[液体输送系统]
    end
    
    A1 --> B2
    A2 --> B2
    B2 --> B3
    B3 --> B1
    B1 --> C1
    C1 --> C2
    B1 --> C3
    C2 --> D1
    C3 --> D2
    D1 --> D3
    D2 --> D3
```

---

## 🔧 硬件要求

### 核心组件

| 组件 | 规格 | 数量 | 作用 |
|------|------|------|------|
| **ESP32开发板** | ESP32-WROOM-32 | 1 | 主控制器 |
| **防水按钮** | 常开型按钮 | 2 | 用户输入接口 |
| **12V水泵** | 直流水泵 | 1 | 液体输送 |
| **12V磁力阀门** | 常闭型电磁阀 | 1 | 液体通路控制 |

### 连接方式

```
ESP32引脚连接图:
┌─────────────────────────────────────┐
│ ESP32-WROOM-32                      │
├─────────────────────────────────────┤
│ GPIO19 ──→ 洗发水按钮 (一端接地)        │
│ GPIO22 ──→ 沐浴露按钮 (一端接地)        │
│ GPIO14 ──→ 水泵PWM控制输入            │
│ GPIO15 ──→ 磁力阀门控制端             │
│ 5V/VIN ──→ 电源正极                  │
│ GND    ──→ 公共地线                  │
└─────────────────────────────────────┘
```

### 外部电路

- **水泵驱动**: 需要合适的电机驱动模块(如L298N)
- **阀门驱动**: 12V继电器模块或MOSFET驱动电路
- **电源**: 12V/2A直流电源适配器
- **保护电路**: 建议添加反向保护二极管

---

## 🚀 快速开始

### 1. 环境准备

```bash
# 安装PlatformIO
pip install platformio

# 或者使用Visual Studio Code插件
# 搜索并安装 "PlatformIO IDE" 插件
```

### 2. 项目下载

```bash
# 克隆项目
git clone https://github.com/SuperJackyOrWork/showerite.git
cd showerite
```

### 3. 编译上传

```bash
# 进入ESP32项目目录
cd ESP32_Project

# 编译项目
pio run

# 上传到ESP32 (确保ESP32已通过USB连接)
pio run --target upload

# 监控串口输出 (可选)
pio device monitor --baud 9600
```

### 4. 验证安装

连接硬件后，串口应该输出：
```
ESP32 智能沐浴系统启动
系统初始化完成，等待用户操作
```

---

## 📁 项目结构

```
showerite/
├── 📄 README.md                           # 项目说明文档 (本文件)
├── 📋 ESP32_Simplified_System_PRD.md      # 产品需求文档
├── 📖 ESP32_Simplified_Code_Complete.md   # 完整代码实现文档
├── 📜 ESP32_PlatformIO_Complete_Code.md   # 历史版本代码文档
│
├── 🗂️ ESP32_Project/                      # PlatformIO项目目录
│   ├── 📄 platformio.ini                  # PlatformIO配置文件
│   └── 📁 src/
│       └── 💻 main.cpp                    # 主程序代码 (172行)
│
├── 🗂️ scripts/                            # 工具脚本
│   └── 🔧 sync_code.sh                   # 代码同步脚本
│
└── 🗂️ Shared/                            # 共享资源目录
```

### 关键文件说明

- **`main.cpp`**: 核心控制程序，包含完整的硬件控制逻辑
- **`platformio.ini`**: PlatformIO项目配置，定义了编译参数和依赖
- **PRD文档**: 详细的产品需求规格，包含技术参数和测试用例
- **完整代码文档**: 带注释的完整代码实现，适合学习和参考

---

## 🎮 使用说明

### 操作方式

| 操作 | 按钮组合 | 系统响应 | LED状态 |
|------|----------|----------|---------|
| **洗发水模式** | 按住GPIO19按钮 | 泵80%功率运行<br/>阀门打开 | - |
| **沐浴露模式** | 按住GPIO22按钮 | 泵100%功率运行<br/>阀门打开 | - |
| **待机模式** | 释放所有按钮 | 泵停止<br/>阀门关闭 | - |
| **安全模式** | 同时按下两个按钮 | 强制进入待机状态 | - |

### 串口输出示例

```
ESP32 智能沐浴系统启动
系统初始化完成，等待用户操作

洗发水模式启动 - 泵运行在80%功率
系统待机 - 所有设备关闭
沐浴露模式启动 - 泵运行在100%功率
系统待机 - 所有设备关闭
```

### 工作流程

1. **系统启动**: ESP32上电，初始化所有硬件接口
2. **待机状态**: 系统等待用户按键输入
3. **模式检测**: 每50ms检测一次按键状态
4. **防抖处理**: 检测到按键变化时进行100ms防抖确认
5. **设备控制**: 根据模式设置PWM值和阀门状态
6. **状态反馈**: 通过串口输出当前工作状态

---

## 📊 技术规格

### 性能参数

| 参数 | 数值 | 说明 |
|------|------|------|
| **主控制器** | ESP32-WROOM-32 | 240MHz双核，520KB SRAM |
| **PWM频率** | 1000Hz | 电机控制标准频率 |
| **PWM分辨率** | 8位 (0-255) | 256级精确控制 |
| **响应时间** | <150ms | 包含100ms防抖时间 |
| **主循环频率** | 20Hz | 50ms循环周期 |
| **串口波特率** | 9600bps | 稳定的调试通信速度 |

### 功率设置

| 模式 | PWM值 | 功率百分比 | 适用场景 |
|------|-------|------------|----------|
| **洗发水模式** | 204 | 80% | 温和清洁，保护头发 |
| **沐浴露模式** | 255 | 100% | 强力清洁，去除污垢 |
| **待机模式** | 0 | 0% | 节能状态，设备关闭 |

### 代码规模

- **总代码行数**: 172行 (包含注释)
- **有效代码行数**: ~120行
- **注释覆盖率**: >30%
- **函数数量**: 6个主要函数
- **内存占用**: <10KB Flash, <2KB RAM

---

## 🛠️ 开发指南

### 开发环境搭建

#### 使用PlatformIO Core (命令行)

```bash
# 1. 安装PlatformIO Core
pip install platformio

# 2. 创建新项目
pio project init --board esp32dev --project-option "framework=arduino"

# 3. 编译项目
pio run

# 4. 上传固件
pio run --target upload

# 5. 串口监控
pio device monitor --baud 9600
```

#### 使用Visual Studio Code

1. 安装VSCode和PlatformIO插件
2. 打开项目文件夹
3. 使用底部工具栏的按钮进行编译和上传

### 代码架构说明

#### 主要函数

```cpp
// 系统初始化 - 配置硬件和串口
void setup()

// 主循环 - 检测输入和控制设备
void loop()

// 用户输入检测 - 按键防抖和模式识别
SystemMode detect_user_input()

// 防抖按键读取 - 消除机械抖动
bool read_button_debounced(int pin)

// 设备控制 - PWM和阀门管理
void control_devices(SystemMode mode)
```

#### 状态机设计

```cpp
enum SystemMode {
    MODE_OFF = 0,        // 待机模式
    MODE_SHAMPOO = 1,    // 洗发水模式
    MODE_SOAP = 2        // 沐浴露模式
};
```

### 自定义配置

#### 修改功率设置

```cpp
// 在main.cpp中修改这些定义
#define SHAMPOO_PWM  204    // 洗发水功率 (0-255)
#define SOAP_PWM     255    // 沐浴露功率 (0-255)
```

#### 修改防抖时间

```cpp
#define DEBOUNCE_DELAY  100  // 防抖延时 (毫秒)
```

#### 修改循环频率

```cpp
void loop() {
    // ... 其他代码 ...
    delay(50);  // 修改这个值改变循环频率
}
```

---

## 🧪 测试验证

### 功能测试清单

#### 基础功能测试

- [ ] **系统启动**: ESP32正常上电，串口输出启动信息
- [ ] **洗发水模式**: 按下GPIO19，泵以80%功率运行，阀门打开
- [ ] **沐浴露模式**: 按下GPIO22，泵以100%功率运行，阀门打开  
- [ ] **待机模式**: 释放按钮，泵停止，阀门关闭
- [ ] **按键防抖**: 快速按压不会导致误触发
- [ ] **冲突处理**: 同时按下两按钮时系统进入安全状态

#### 性能测试

```bash
# 使用万用表测试PWM输出
GPIO14 洗发水模式: ~80% duty cycle @ 1kHz
GPIO14 沐浴露模式: 100% duty cycle @ 1kHz
GPIO14 待机模式:   0% duty cycle

# 验证阀门控制
GPIO15 工作模式: 3.3V
GPIO15 待机模式: 0V

# 测试响应时间
按键按下到设备响应: <150ms
```

#### 压力测试

- **连续运行**: 系统连续工作1小时无故障
- **快速切换**: 快速按钮切换100次系统稳定
- **电源波动**: 电压波动±10%系统正常工作

### 调试工具

#### 串口监控

```bash
# PlatformIO串口监控
pio device monitor --baud 9600

# Arduino IDE串口监控
工具 -> 串口监视器 -> 9600波特率
```

#### 示波器测试

- **PWM信号**: GPIO14输出PWM波形
- **阀门控制**: GPIO15数字信号
- **时序分析**: 按键响应时间测量

---

## 🚨 故障排除

### 常见问题

#### 1. 编译错误

**问题**: `fatal error: Arduino.h: No such file or directory`

**解决方案**:
```bash
# 确保使用正确的框架
pio platform install espressif32
pio run --target clean
pio run
```

#### 2. 上传失败

**问题**: `Failed to connect to ESP32`

**解决方案**:
```bash
# 检查端口和驱动
ls /dev/cu.*  # macOS
ls /dev/ttyUSB* # Linux

# 手动进入下载模式
按住BOOT按钮 -> 按RESET按钮 -> 释放RESET -> 释放BOOT -> 重新上传
```

#### 3. 串口无输出

**问题**: 串口监控器无任何输出

**解决方案**:
- 检查波特率设置 (确保为9600)
- 检查USB线缆质量
- 尝试按下ESP32的RESET按钮
- 检查驱动程序安装

#### 4. PWM控制无效

**问题**: 水泵不响应PWM控制

**解决方案**:
```cpp
// 检查PWM配置
Serial.print("PWM Channel: "); Serial.println(PWM_CHANNEL);
Serial.print("PWM Value: "); Serial.println(pwm_value);

// 验证GPIO连接
digitalWrite(PWM_PUMP, HIGH);  // 测试引脚
delay(1000);
digitalWrite(PWM_PUMP, LOW);
```

#### 5. 按键响应异常

**问题**: 按键无响应或误触发

**解决方案**:
- 检查按键接线 (一端接地，另一端接GPIO)
- 调整防抖延时
- 检查按键机械性能

### 调试技巧

```cpp
// 启用调试输出
#define DEBUG_MODE 1

#if DEBUG_MODE
  Serial.print("[DEBUG] Current mode: ");
  Serial.println(current_mode);
#endif

// 添加状态LED (可选)
digitalWrite(LED_BUILTIN, current_mode != MODE_OFF);
```

---

## 🤝 贡献指南

我们欢迎各种形式的贡献！

### 如何贡献

1. **Fork** 本仓库
2. 创建你的功能分支: `git checkout -b feature/AmazingFeature`
3. 提交你的修改: `git commit -m 'Add some AmazingFeature'`
4. 推送到分支: `git push origin feature/AmazingFeature`
5. 创建一个 **Pull Request**

### 贡献类型

- 🐛 **Bug修复**: 发现并修复代码问题
- ✨ **新功能**: 添加新的功能特性
- 📚 **文档改进**: 完善文档和注释
- 🎨 **代码优化**: 提高代码质量和性能
- 🧪 **测试增强**: 添加或改进测试用例

### 代码规范

- 使用有意义的变量和函数名
- 添加清晰的中文注释
- 遵循Arduino编程风格
- 确保代码能够编译通过

### Issue报告

发现问题时，请提供：
- ESP32开发板型号
- PlatformIO版本
- 完整的错误信息
- 复现步骤

---

## 📄 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

---

## 🙏 致谢

- **Espressif Systems** - ESP32芯片和开发工具
- **PlatformIO** - 优秀的嵌入式开发平台
- **Arduino Community** - 丰富的开源生态
- **所有贡献者** - 感谢每一个提供帮助的人

---

## 📞 联系我们

- **项目维护者**: SuperJackyOrWork
- **项目主页**: https://github.com/SuperJackyOrWork/showerite
- **问题反馈**: [GitHub Issues](https://github.com/SuperJackyOrWork/showerite/issues)

---

## 🔄 版本历史

### v1.0.0 (2025-01-09)
- ✨ 初始版本发布
- 🔧 实现单泵+磁力阀门控制系统
- 🎛️ 支持双模式功率控制 (80%/100%)
- 📝 完整的PWM控制和防抖处理
- 📚 详细的文档和测试用例

---

<div align="center">

**⭐ 如果这个项目对你有帮助，请给我们一个星标！**

[![Stars](https://img.shields.io/github/stars/SuperJackyOrWork/showerite?style=social)](https://github.com/SuperJackyOrWork/showerite/stargazers)
[![Forks](https://img.shields.io/github/forks/SuperJackyOrWork/showerite?style=social)](https://github.com/SuperJackyOrWork/showerite/network/members)
[![Issues](https://img.shields.io/github/issues/SuperJackyOrWork/showerite?style=social)](https://github.com/SuperJackyOrWork/showerite/issues)

</div>

---

*Made with ❤️ by the ESP32 Smart Shower Team*