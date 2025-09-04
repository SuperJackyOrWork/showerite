# ESP32智能沐浴系统

这是一个基于ESP32的智能沐浴控制系统，支持洗发水和沐浴露两种模式的自动化配比控制。

## 主要特性
- 单泵+磁力阀门控制系统
- 洗发水模式：80%功率
- 沐浴露模式：100%功率  
- 简化代码：172行实现
- PWM精密控制：1kHz频率，8位精度

## 项目结构
- `ESP32_Project/` - PlatformIO项目文件
- `ESP32_Simplified_System_PRD.md` - 产品需求文档
- `ESP32_Simplified_Code_Complete.md` - 完整代码实现文档

## 快速开始
```bash
pio run --target upload
pio device monitor --baud 9600
```
