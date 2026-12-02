#include "mcp_server.h"
#include <esp_log.h>
#include <driver/uart.h>
#include <driver/gpio.h>
#include <string>
#include <cstring>
#include <vector>

#define TAG "机器人事件"

// === 硬件引脚配置 ===
#define ROBOT_UART_NUM      UART_NUM_1
#define ROBOT_TX_PIN        GPIO_NUM_18
#define ROBOT_RX_PIN        GPIO_NUM_17
#define ROBOT_BAUD_RATE     115200

using namespace std;
class Hexapod_Robot;
static Hexapod_Robot* g_robot_instance = nullptr;
class Hexapod_Robot {
private:
    bool robot_ready_ = false;
    bool cam_ready_ = true;

public:
    explicit Hexapod_Robot() {
        g_robot_instance = this;
        // 1. 初始化机器人串口
        const uart_config_t robot_cfg = {
            .baud_rate = ROBOT_BAUD_RATE,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
            .source_clk = UART_SCLK_DEFAULT,
        };
        if (uart_driver_install(ROBOT_UART_NUM, 2048, 0, 0, NULL, 0) == ESP_OK &&
            uart_param_config(ROBOT_UART_NUM, &robot_cfg) == ESP_OK &&
            uart_set_pin(ROBOT_UART_NUM, ROBOT_TX_PIN, ROBOT_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) == ESP_OK) {
            robot_ready_ = true;
            ESP_LOGI(TAG, "机器人底盘连接成功！");
        }


        auto& server = McpServer::GetInstance();

        // --- 工具1：控制身体动作 ---
        
        // 【关键修复1】显式构造 vector，避免初始化列表报错
        std::vector<Property> body_args;
        // 【关键修复2】使用 correct enum: kPropertyTypeString / kPropertyTypeInteger
        body_args.emplace_back("action_name", kPropertyTypeString); 
        // 构造函数参数: 名字, 类型, 默认值, 最小值, 最大值
        body_args.emplace_back("repeat_times", kPropertyTypeInteger, 1, 1, 3);

        server.AddTool("robot.express_body_language", 
            "控制机器人的肢体语言。参数: action_name(hello, acting_cute, dance, attack, defence,stand, respect), repeat_times(1-3).",
            PropertyList(body_args), 
            [this](const PropertyList& args) -> std::string {
                if (!robot_ready_) return "错误：机器人未连接";

                string action = "hello"; 
                int repeats = 1;

                // 【关键修复3】使用 const_cast 解决迭代器 const 问题
                PropertyList& mutable_args = const_cast<PropertyList&>(args);

                for (auto& prop : mutable_args) {
                    // 【关键修复4】显式指定 value 的模板类型
                    if (prop.name() == "action_name") {
                        if (!prop.value<std::string>().empty()) {
                            action = prop.value<std::string>();
                        }
                    }
                    if (prop.name() == "repeat_times") {
                        repeats = prop.value<int>();
                    }
                }
                
                // 动作映射
                const char* cmd = nullptr;
                if (action == "hello") cmd = "HELLO\n";
                else if (action == "shake_head") cmd = "SHAKE\n";
                else if (action == "acting_cute") cmd = "ACTING_CUTE\n";
                else if (action == "dance") cmd = "DANCE\n";
                else if (action == "attack") cmd = "ATTACK\n";
                else if (action == "defence") cmd = "DEFENCE\n";
                else if (action == "stand") cmd = "STAND\n";
                else if (action == "respect") cmd = "RESPECT\n";
                else return "错误：未知的动作(" + action + ")";

                // 发送指令
                for(int i=0; i<repeats; i++) {
                    uart_write_bytes(ROBOT_UART_NUM, cmd, strlen(cmd));
                    if(repeats > 1) vTaskDelay(pdMS_TO_TICKS(500));
                }

                ESP_LOGI(TAG, "执行动作: %s", action.c_str());
                return "动作已执行: " + action; 
            }
        );

        // --- 工具2：视觉观察 ---
        server.AddTool("robot.look_around", 
            "使用摄像头观察周围。当用户问‘你看到了什么’时调用。",
            PropertyList(), 
            [this](const PropertyList&) -> std::string {
                if (!cam_ready_) return "错误：摄像头未连接";

                ESP_LOGI(TAG, "正在调用视觉观察...");
                
                uart_flush_input(ROBOT_UART_NUM);
                const char* q = "QUERY_VISION\n";
                uart_write_bytes(ROBOT_UART_NUM, q, strlen(q));

                uint8_t buf[256];
                int len = uart_read_bytes(ROBOT_UART_NUM, buf, sizeof(buf)-1, pdMS_TO_TICKS(2000));
                
                if (len > 0) {
                    buf[len] = 0;
                    string resp = (char*)buf;
                    string prefix = "VISION_RESULT:";
                    size_t pos = resp.find(prefix);
                    if (pos != string::npos) {
                        return resp.substr(pos + prefix.length()); 
                    }
                    return resp; 
                }

                return std::string("我看了一圈，但好像什么都没看清 (无响应)");
            }
        );
    }
    // [新增 3] 发送状态的函数
    void SyncState(const char* state) {
        if (!robot_ready_) return;
        char buf[64];
        // 转换成大写指令：STATE:LISTENING
        if (strcmp(state, "listening") == 0) snprintf(buf, sizeof(buf), "STATE:LISTENING\n");
        else if (strcmp(state, "speaking") == 0) snprintf(buf, sizeof(buf), "STATE:SPEAKING\n");
        else if (strcmp(state, "processing") == 0) snprintf(buf, sizeof(buf), "STATE:THINKING\n");
        else if (strcmp(state, "idle") == 0) snprintf(buf, sizeof(buf), "STATE:IDLE\n");
        else return;

        uart_write_bytes(ROBOT_UART_NUM, buf, strlen(buf));
        ESP_LOGI(TAG, "状态同步 -> 机器人: %s", buf);
    }

    // [新增 4] 发送表情的函数
    void SyncEmotion(const char* emotion) {
        if (!robot_ready_) return;
        char buf[64];
        // 直接发送表情：EMOTION:happy
        snprintf(buf, sizeof(buf), "EMOTION:%s\n", emotion);
        uart_write_bytes(ROBOT_UART_NUM, buf, strlen(buf));
        ESP_LOGI(TAG, "表情同步 -> 机器人: %s", buf);
    }
};

// [新增 5] === 全局接口函数 (C风格) ===
// 这两个函数就是外部调用的“电话号码”
extern "C" void Robot_On_State_Changed(const char* state) {
    if (g_robot_instance) g_robot_instance->SyncState(state);
}

extern "C" void Robot_On_Emotion_Changed(const char* emotion) {
    if (g_robot_instance) g_robot_instance->SyncEmotion(emotion);
}