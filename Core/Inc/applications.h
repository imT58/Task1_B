#ifndef APP_H
#define APP_H
//--------------
#include"main.h"
#include<stdint.h>
#include"tim.h"
//--------------
#define UP 1
#define DOWN 0

#define controllor_k1 0
#define controllor_joystick 1
#define executor_LED 0
#define executor_servo 1

#define Y 1
#define N 0

//--------------------
typedef struct {
    int8_t start_byte[2];

    uint8_t led_mode;//0不亮；1轮流呼吸；2表示只有D1D2闪；3表示只有D3D4闪
    uint8_t breath_level;//呼吸灯档位
    uint8_t breath_index;//当前呼吸的LED编号
    uint8_t led_change_direction;//四个灯轮流亮的顺序
    uint8_t breath_circular;//呼吸计数轮次

    uint8_t controller;//控制器0是k1,1是摇杆
    uint8_t executor;//执行器0是LED，1是舵机

    uint8_t servo_angle;
    

}data;
extern data rc_data;
extern uint8_t databuf[20];
extern int breath_level;
extern int last_cplt_rx;
extern int8_t UART_state;
//-----------------------------------------------
void breath_tick();
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);

//-------------------
#endif






