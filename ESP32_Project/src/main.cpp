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