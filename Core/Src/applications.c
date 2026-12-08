#include"main.h"
#include<stdint.h>
#include"applications.h"
#include"tim.h"
#include"usart.h"
//------------------------
data rc_data;//从动变量用这里的
uint8_t databuf[20]={0};
int cmp_LED=0;//LED比较寄存器
//LED用的TIM2，1ms触发一次回调函数,一共数1000个数
float cmp_servo=150.0f;//舵机比较寄存器，50-250对应0-180度
//servo用的TIM3，20ms触发一次回调函数,一共数2000个数
//0-180度对应的cmp是50-250
int breath_direction=UP;//呼吸灯，UP为正在变亮，DOWN为变暗
int breath_level=0;
int blink_tick=0;//闪烁的时候用来计时的
int last_cplt_rx=0;//上一次完整接受到有效帧的时间
int8_t UART_state=N;//串口通信状态
uint8_t ok[2]={0xAA,0xFF};
//------------------
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
    if(htim->Instance==TIM2){//1ms触发一次,用于LED
        if(rc_data.led_mode==3){//闪烁模式，周期为1s
            blink_tick++;
            if(blink_tick>=1000)blink_tick=0;
            if(blink_tick>=0&&blink_tick<500){
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 999);
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 999);
            }else{
                 __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
            }
        }else{
            switch (breath_level)//改变寄存器值
            {
            case 0://不亮
                cmp_LED=0;
                breath_direction=UP;
                break;
            case 1:
                for(int i=0;i<4;i++)breath_tick();
                break;
                //每毫秒比较寄存器+4，250ms后达到计数上限并变向，再250ms后切换下一个灯
            case 2:
                for(int i=0;i<2;i++)breath_tick();
                break;
                //每毫秒比较寄存器+2，500ms后达到计数上限并变向，再500ms后切换下一个灯
            case 3:
                breath_tick();
                break;
                //每毫秒比较寄存器+1，1000ms后达到计数上限并变向，再1000ms后切换下一个灯
            default:
                break;
            }
            //---------------------------------
            switch (rc_data.breath_index)//改变灯亮度
            {
            case 2:
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, cmp_LED);//红色，2号
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
                break;
            case 3:
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, cmp_LED);//绿色，3号
                break;
            default:
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
                __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
                break;
            }
        }
    }
//--------------------------------------
    if(htim->Instance==TIM3){//舵机的,50hz
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,(uint8_t)cmp_servo);
    }
}

//---------------------------------------
void breath_tick(){//一次呼吸的寄存器值
    if(breath_direction==UP){
        cmp_LED++;
        if(cmp_LED==1000-1){//直到计数达到上限就变向
            breath_direction=DOWN;
        }
    }
    else{
        cmp_LED--;
        if(cmp_LED==0){
            breath_direction=UP;
        }
    }
}
//------------------
void HAL_UARTEx_RxCpltCallback(UART_HandleTypeDef *huart){
    if(huart==&huart1){
        UART_state=Y;

        rc_data.start_byte[0]=databuf[0];
        rc_data.start_byte[1]=databuf[1];
        
        rc_data.led_mode=databuf[2];
        rc_data.breath_level=databuf[3];
        rc_data.breath_index=databuf[4];
        rc_data.led_change_direction=databuf[5];
        rc_data.breath_circular=databuf[6];
        rc_data.controller=databuf[7];
        rc_data.executor=databuf[8];
        rc_data.servo_angle=databuf[9];

        if(rc_data.executor==executor_LED){
            if(rc_data.led_mode==0||rc_data.led_mode==2)breath_level=0;
            else{
            breath_level=rc_data.breath_level;//LED呼吸的时候实时更新数据
            cmp_servo=150;//舵机不执行的时候置于中间
            }
        }else{
            cmp_servo=(float)(rc_data.servo_angle)*10.0f/9.0f+50.0f;
        }

        last_cplt_rx=HAL_GetTick();
        HAL_UART_Transmit_IT(&huart1,ok,2);
        HAL_UART_Receive_IT(&huart1,databuf,10);
    }
}













