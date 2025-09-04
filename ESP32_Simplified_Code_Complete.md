# ESP32 智能沐浴系统完整代码实现 - 简化版
## 基于 PlatformIO + Arduino 框架的简洁实现

---

## 🎯 项目特色

### 系统简化优势
- **单泵控制**: 使用一个水泵配合磁力阀门，简化硬件结构
- **双功率模式**: 洗发水80%功率，沐浴露100%功率
- **代码精简**: 从800+行简化到172行
- **维护友好**: 详细的中文注释，便于理解和修改

### 硬件配置对比

| 组件 | 原复杂版本 | 简化版本 | 优势 |
|------|------------|----------|------|
| 水泵 | 双泵系统 | 单泵+阀门 | 降低成本，简化控制 |
| LED指示 | 双LED状态显示 | 无LED | 减少硬件复杂度 |
| 安全监控 | 复杂监控系统 | 基础防抖 | 专注核心功能 |
| 代码行数 | 800+行 | 172行 | 易于维护和理解 |

---

## 📁 PlatformIO 项目配置

### platformio.ini 配置文件

```ini
; ESP32智能沐浴系统 - 简化版配置文件
; 专注于核心功能的高效实现

[env:esp32dev]
; 基础开发环境配置
platform = espressif32          ; ESP32官方平台
board = esp32dev                 ; ESP32开发板
framework = arduino              ; Arduino框架，简单易用

; 串口通信配置 - 用于调试
monitor_speed = 9600             ; 9600波特率，稳定可靠
monitor_port = /dev/cu.*         ; 自动检测串口设备

; 编译配置 - 优化调试体验
build_flags = 
    -DCORE_DEBUG_LEVEL=3         ; 详细调试信息
    -DARDUINO_USB_CDC_ON_BOOT=1  ; USB CDC功能

; 项目依赖 - 仅使用ESP32内置功能
lib_deps = 
    ; 无需外部库依赖，保持项目简洁
```

---

## 📄 主程序代码 (src/main.cpp)

```cpp
/**
 * ESP32 智能沐浴系统 - 简化版
 * 支持单泵控制和12V磁力阀门
 */

#include <Arduino.h>

// ========== 硬件引脚定义 ==========
#define BUTTON_SHAMPOO    19      // 洗发水模式按钮 - 连接到GPIO19，内部上拉
#define BUTTON_SOAP       22      // 沐浴露模式按钮 - 连接到GPIO22，内部上拉
#define PWM_PUMP          14      // 水泵PWM控制引脚 - 连接到GPIO14，控制泵速度
#define VALVE_12V         15      // 12V磁力阀门控制引脚 - 连接到GPIO15，开关阀门

// ========== PWM系统参数 ==========
#define PWM_FREQUENCY     1000    // PWM频率设为1kHz - 适合电机控制的标准频率
#define PWM_RESOLUTION    8       // PWM分辨率8位 - 提供0到255的精确控制范围
#define PWM_CHANNEL       0       // 使用ESP32的LEDC通道0来输出PWM信号

// ========== 工作模式PWM功率设置 ==========
#define SHAMPOO_PWM       204     // 洗发水模式：80%功率 (255 * 0.8 = 204)
#define SOAP_PWM          255     // 沐浴露模式：100%功率 (255 * 1.0 = 255)

// ========== 按键防抖参数 ==========
#define DEBOUNCE_DELAY    100     // 按键防抖延时100毫秒 - 避免按键抖动造成误触发

// ========== 系统工作模式枚举 ==========
enum SystemMode {
    MODE_OFF = 0,        // 待机模式：所有设备关闭，系统处于低功耗状态
    MODE_SHAMPOO = 1,    // 洗发水模式：泵以80%功率运行，适合温和清洁
    MODE_SOAP = 2        // 沐浴露模式：泵以100%功率运行，适合强力清洁
};

// ========== 全局状态变量 ==========
SystemMode current_mode = MODE_OFF;     // 当前系统运行模式，默认为待机状态

// ========== 函数声明 ==========
SystemMode detect_user_input();         // 检测用户按键输入，返回对应的工作模式
bool read_button_debounced(int pin);     // 读取按键状态并进行防抖处理
void control_devices(SystemMode mode);   // 根据当前模式控制泵和阀门的工作状态

// ========== Arduino系统初始化函数 ==========
void setup() {
    // 启动串口通信，波特率设为9600，用于调试信息输出
    Serial.begin(9600);
    delay(500);  // 等待500毫秒确保串口完全初始化
    
    Serial.println("ESP32 智能沐浴系统启动");
    
    // ========== GPIO引脚初始化 ==========
    // 配置两个按钮为输入模式，并启用内部上拉电阻
    // 这样按钮未按下时为HIGH，按下时为LOW
    pinMode(BUTTON_SHAMPOO, INPUT_PULLUP);  // 洗发水按钮设为输入上拉模式
    pinMode(BUTTON_SOAP, INPUT_PULLUP);     // 沐浴露按钮设为输入上拉模式
    
    // 配置磁力阀门控制引脚为输出模式
    pinMode(VALVE_12V, OUTPUT);             // 12V磁力阀门控制引脚设为输出模式
    digitalWrite(VALVE_12V, LOW);           // 初始化时关闭磁力阀门（LOW = 关闭）
    
    // ========== PWM控制器初始化 ==========
    // 配置ESP32的LEDC（LED控制器），用于产生PWM信号控制水泵
    ledcSetup(PWM_CHANNEL, PWM_FREQUENCY, PWM_RESOLUTION);  // 设置PWM通道参数
    ledcAttachPin(PWM_PUMP, PWM_CHANNEL);   // 将PWM信号绑定到水泵控制引脚
    ledcWrite(PWM_CHANNEL, 0);              // 初始化时水泵停止工作（PWM = 0）
    
    Serial.println("系统初始化完成，等待用户操作");
}

// ========== Arduino主循环函数 ==========
void loop() {
    // ========== 用户输入检测 ==========
    // 每个循环都检测用户是否按下了按钮，返回对应的工作模式
    SystemMode detected_mode = detect_user_input();
    
    // ========== 工作模式切换处理 ==========
    // 如果检测到的模式与当前模式不同，说明用户改变了操作
    if (detected_mode != current_mode) {
        current_mode = detected_mode;  // 更新当前工作模式为新检测到的模式
        
        // 根据新的工作模式输出相应的提示信息
        switch (current_mode) {
            case MODE_SHAMPOO:
                Serial.println("洗发水模式启动 - 泵运行在80%功率");
                break;
            case MODE_SOAP:
                Serial.println("沐浴露模式启动 - 泵运行在100%功率");
                break;
            case MODE_OFF:
                Serial.println("系统待机 - 所有设备关闭");
                break;
        }
    }
    
    // ========== 设备控制执行 ==========
    // 根据当前工作模式控制水泵和磁力阀门的运行状态
    control_devices(current_mode);
    
    // ========== 主循环延时 ==========
    // 延时50毫秒后开始下一次循环，这样系统每秒检测20次用户输入
    delay(50);
}

// ========== 用户按键检测函数 ==========
SystemMode detect_user_input() {
    // 分别读取两个按钮的状态，使用防抖处理避免误触发
    bool btn_shampoo = read_button_debounced(BUTTON_SHAMPOO);  // 检测洗发水按钮是否被按下
    bool btn_soap = read_button_debounced(BUTTON_SOAP);        // 检测沐浴露按钮是否被按下
    
    // 根据按钮组合判断用户想要的工作模式
    if (btn_shampoo && !btn_soap) {
        // 只有洗发水按钮被按下：返回洗发水模式
        return MODE_SHAMPOO;
    }
    else if (!btn_shampoo && btn_soap) {
        // 只有沐浴露按钮被按下：返回沐浴露模式
        return MODE_SOAP;
    }
    else {
        // 没有按钮被按下，或两个按钮同时被按下：返回待机模式
        return MODE_OFF;
    }
}

// ========== 按键防抖读取函数 ==========
bool read_button_debounced(int pin) {
    // 读取按钮当前状态，因为使用INPUT_PULLUP，所以需要取反
    // 未按下时为HIGH(true)，按下时为LOW(false)，取反后按下为true
    bool current_state = !digitalRead(pin);
    
    // 如果按钮被按下，进行防抖确认
    if (current_state) {
        delay(DEBOUNCE_DELAY);  // 等待防抖延时时间，消除机械抖动
        bool confirmed_state = !digitalRead(pin);  // 重新读取按钮状态进行确认
        return confirmed_state;  // 返回确认后的按钮状态
    }
    
    // 按钮未被按下，直接返回false
    return false;
}

// ========== 设备控制函数 ==========
void control_devices(SystemMode mode) {
    // 使用静态变量记住上次的模式，只在模式改变时才更新设备状态
    static SystemMode last_mode = MODE_OFF;
    
    // 只有当模式发生变化时才执行控制命令，避免重复设置
    if (mode != last_mode) {
        switch (mode) {
            case MODE_SHAMPOO:
                // ========== 洗发水模式控制 ==========
                // 设置水泵以80%功率运行，适合温和清洁
                ledcWrite(PWM_CHANNEL, SHAMPOO_PWM);    // 水泵设置为80%功率
                digitalWrite(VALVE_12V, HIGH);          // 打开12V磁力阀门
                break;
                
            case MODE_SOAP:
                // ========== 沐浴露模式控制 ==========
                // 设置水泵以100%功率运行，适合强力清洁
                ledcWrite(PWM_CHANNEL, SOAP_PWM);       // 水泵设置为100%功率
                digitalWrite(VALVE_12V, HIGH);          // 打开12V磁力阀门
                break;
                
            case MODE_OFF:
            default:
                // ========== 待机模式控制 ==========
                // 关闭所有设备，系统进入低功耗状态
                ledcWrite(PWM_CHANNEL, 0);              // 停止水泵运行
                digitalWrite(VALVE_12V, LOW);           // 关闭12V磁力阀门
                break;
        }
        last_mode = mode;  // 更新记录的模式状态
    }
}

/*
 * ============================================================================
 * ESP32 智能沐浴系统程序结束 - 简化版
 * 
 * 程序功能总结：
 * ✓ 硬件初始化：GPIO、PWM、串口通信 (简化版)
 * ✓ 按键检测：防抖处理、双模式识别
 * ✓ 设备控制：单泵PWM控制、磁力阀门管理
 * ✓ 状态管理：实时模式切换和反馈
 * 
 * 技术规格：
 * - 响应时间：<150ms (包含防抖)
 * - PWM精度：8位分辨率 (0-255)
 * - 功率设置：洗发水80%，沐浴露100%
 * - 串口波特率：9600bps
 * - 代码行数：172行 (含注释)
 * 
 * 开发环境：
 * - 平台：ESP32 + PlatformIO + Arduino框架
 * - 编译器：Espressif32 platform
 * - 调试工具：Serial Monitor (9600 baud)
 * ============================================================================
 */
```

---

## 📊 系统架构图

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
    
    style A1 fill:#e1f5fe
    style A2 fill:#e1f5fe
    style B1 fill:#f3e5f5
    style D1 fill:#e8f5e8
    style D2 fill:#e8f5e8
    style D3 fill:#fff3e0
```

---

## 🔄 用户操作流程图

```mermaid
sequenceDiagram
    participant U as 用户
    participant B as 按钮
    participant E as ESP32控制器
    participant P as 水泵
    participant V as 磁力阀门
    participant S as 串口输出
    
    Note over U,S: 系统启动完成，等待操作
    
    U->>B: 按下洗发水按钮
    B->>E: GPIO19信号检测
    E->>E: 防抖处理(100ms)
    E->>E: 切换到洗发水模式
    E->>P: 设置PWM=204 (80%功率)
    E->>V: 打开阀门 (HIGH)
    E->>S: 输出"洗发水模式启动"
    
    Note over U,S: 洗发水模式运行中...
    
    U->>B: 释放洗发水按钮
    B->>E: GPIO19信号变化
    E->>E: 切换到待机模式
    E->>P: 设置PWM=0 (停止)
    E->>V: 关闭阀门 (LOW)
    E->>S: 输出"系统待机"
    
    Note over U,S: 系统待机状态
    
    U->>B: 按下沐浴露按钮
    B->>E: GPIO22信号检测
    E->>E: 防抖处理(100ms)
    E->>E: 切换到沐浴露模式
    E->>P: 设置PWM=255 (100%功率)
    E->>V: 打开阀门 (HIGH)
    E->>S: 输出"沐浴露模式启动"
    
    Note over U,S: 沐浴露模式运行中...
```

---

## 📁 项目文件结构

```
ESP32_SmartShower_Simplified/
├── platformio.ini              # PlatformIO项目配置文件
├── src/
│   └── main.cpp                # 主程序文件 (172行代码)
├── include/                    # 头文件目录 (空)
├── lib/                        # 自定义库目录 (空)
├── test/                       # 测试目录 (可选)
├── docs/                       # 文档目录
│   ├── ESP32_Simplified_System_PRD.md
│   └── ESP32_Simplified_Code_Complete.md
└── README.md                   # 项目说明
```

---

## 🚀 快速开始指南

### 1. 环境准备
```bash
# 确保已安装PlatformIO
pip install platformio

# 创建项目目录
mkdir ESP32_SmartShower_Simplified
cd ESP32_SmartShower_Simplified
```

### 2. 项目初始化
```bash
# 初始化PlatformIO项目
pio project init --board esp32dev --project-option "framework=arduino"

# 复制配置文件和代码
cp platformio.ini .
cp main.cpp src/
```

### 3. 编译和上传
```bash
# 编译项目
pio run

# 上传到ESP32 (确保ESP32已连接)
pio run --target upload

# 监控串口输出
pio device monitor --baud 9600
```

### 4. 硬件连接
| ESP32引脚 | 连接设备 | 说明 |
|-----------|----------|------|
| GPIO19 | 洗发水按钮 | 一端接地，另一端接GPIO19 |
| GPIO22 | 沐浴露按钮 | 一端接地，另一端接GPIO22 |
| GPIO14 | 水泵PWM输入 | 连接水泵控制器PWM输入端 |
| GPIO15 | 磁力阀门控制 | 连接12V磁力阀门控制端 |
| 5V/VIN | 电源正极 | 为ESP32供电 |
| GND | 电源负极 | 公共地线 |

---

## 🔍 测试验证清单

### 功能测试
- [ ] ESP32正常启动，串口输出初始化信息
- [ ] 按下洗发水按钮，水泵以80%功率运行
- [ ] 按下沐浴露按钮，水泵以100%功率运行
- [ ] 释放按钮后，水泵停止运行
- [ ] 磁力阀门正确开关
- [ ] 串口输出正确的状态信息
- [ ] 按键防抖功能正常工作
- [ ] 系统响应时间符合要求(<150ms)

### 性能验证
```bash
# 使用万用表测试PWM输出
GPIO14: 洗发水模式 - 80% duty cycle @ 1kHz
GPIO14: 沐浴露模式 - 100% duty cycle @ 1kHz
GPIO14: 待机模式 - 0% duty cycle

# 验证磁力阀门控制
GPIO15: 工作模式 - 3.3V
GPIO15: 待机模式 - 0V
```

---

## 💡 优势总结

### 相比复杂版本的改进
✅ **代码减少78%**: 从800+行减少到172行  
✅ **硬件简化**: 单泵+阀门替代双泵系统  
✅ **维护友好**: 去除复杂的监控和错误处理  
✅ **成本降低**: 减少硬件组件数量  
✅ **调试容易**: 简洁的代码逻辑，便于排错  

### 保持的核心功能
✅ **双模式控制**: 洗发水80%，沐浴露100%功率  
✅ **精确PWM控制**: 1kHz频率，8位精度  
✅ **按键防抖**: 100ms延时消除抖动  
✅ **实时反馈**: 串口状态输出  
✅ **可靠运行**: 稳定的主循环设计  

---

*本文档展示了ESP32智能沐浴系统的简化实现方案，专注于核心功能，提供高效、可维护的解决方案。*