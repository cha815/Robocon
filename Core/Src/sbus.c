#include "sbus.h"
#include "usart.h"
#include <stdint.h>

struct SBUS_t sbus;
struct SBUS_State_t sbus_state;
struct SBUS_joystick_t sbus_joystick;

volatile uint8_t sbus_rx_head = 0U;
volatile uint8_t sbus_rx_sta = 0U;
volatile uint8_t sbus_rx_index = 0U;
volatile uint8_t sbus_rx_buf[SBUS_FRAME_LEN] = {0};



void SbusRxInit(void)
{
    sbus_rx_head = 0U;
    sbus_rx_sta = 0U;  //接收一帧数据完成的标志位
    sbus_rx_index = 0U;

    //打开 UART3的RXNE、PE和ERR中断源，以便在接收数据时能够触发中断服务程序来处理接收到的数据。
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_PE);
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_ERR);
}

//解包
void SbusParseTask(struct SBUS_joystick_t *sbus_joystick)
{
    uint8_t frame[SBUS_FRAME_LEN];

    if (sbus_rx_sta == 0U)
    {
        return;
    }
    //接收完成；禁用 USART3 的中断，防止在处理数据时被新的数据打断。接着将接收到的数据从 sbus_rx_buf 中复制到本地的 frame 数组中
    NVIC_DisableIRQ(USART3_IRQn);
    for (uint8_t i = 0U; i < SBUS_FRAME_LEN; i++)
    {
        frame[i] = sbus_rx_buf[i];
    }
    sbus_rx_sta = 0U;
    sbus_rx_head = 0U;
    sbus_rx_index = 0U;
    NVIC_EnableIRQ(USART3_IRQn);
    //包头不是0x0F，说明数据不合法，直接丢弃；
    if (frame[0] != SBUS_START_BYTE)
    {
        return;
    }

    sbus.head = frame[0];
    sbus.flag = frame[23];
    sbus.end = frame[24];

    sbus.ch[0]  = ((frame[2] << 8)  + frame[1]) & 0x07ff;
    sbus.ch[1]  = ((frame[3] << 5)  + (frame[2] >> 3)) & 0x07ff;
    sbus.ch[2]  = ((frame[5] << 10) + (frame[4] << 2) + (frame[3] >> 6)) & 0x07ff;
    sbus.ch[3]  = ((frame[6] << 7)  + (frame[5] >> 1)) & 0x07ff;
    sbus.ch[4]  = ((frame[7] << 4)  + (frame[6] >> 4)) & 0x07ff;
    sbus.ch[5]  = ((frame[9] << 9)  + (frame[8] << 1) + (frame[7] >> 7)) & 0x07ff;
    sbus.ch[6]  = ((frame[10] << 6) + (frame[9] >> 2)) & 0x07ff;
    sbus.ch[7]  = ((frame[11] << 3) + (frame[10] >> 5)) & 0x07ff;
    sbus.ch[8]  = ((frame[13] << 8) + frame[12]) & 0x07ff;
    sbus.ch[9]  = ((frame[14] << 5) + (frame[13] >> 3)) & 0x07ff;
    sbus.ch[10] = ((frame[16] << 10) + (frame[15] << 2) + (frame[14] >> 6)) & 0x07ff;
    sbus.ch[11] = ((frame[17] << 7) + (frame[16] >> 1)) & 0x07ff;
    sbus.ch[12] = ((frame[18] << 4) + (frame[17] >> 4)) & 0x07ff;
    sbus.ch[13] = ((frame[20] << 9) + (frame[19] << 1) + (frame[18] >> 7)) & 0x07ff;
    sbus.ch[14] = ((frame[21] << 6) + (frame[20] >> 2)) & 0x07ff;
    sbus.ch[15] = ((frame[22] << 3) + (frame[21] >> 5)) & 0x07ff;

}


//拨杆解析函数(根据通道值判断拨杆状态,传入两个结构体指针，一个是sbus数据结构体指针，一个是sbus状态结构体指针)
//注意SA，SC只有两档(存的值是0，1)
//应用层调用的话，只需要传入sbus_state的结构体地址，然后访问数组的值做判断就可以)

/* ----------------------------6 - 16日已测试------------------------------------------------------- */
void Sbus_SwitchStateParse(struct SBUS_t *sbus, struct SBUS_State_t *sbus_state)
{   
    //SA
    if (sbus -> ch[9] == 353U)
    {
        sbus_state->ch_state[0] = 0U;  //初始
    }
    else if (sbus->ch[9] == 1695U)
    {
        sbus_state->ch_state[0] = 1U;  //下一档
    }
    //SB
    if (sbus -> ch[4] == 353U)
    {
        sbus_state->ch_state[1] = 0U;  //初始 
    }
    else if (sbus->ch[4] == 1024U)
    {
        sbus_state->ch_state[1] = 1U;  //中
    }
    else if (sbus->ch[4] == 1695U)
    {
        sbus_state->ch_state[1] = 2U;  //最下一档
    }
    //SD
    if (sbus -> ch[8] == 353U)
    {
        sbus_state->ch_state[2] = 0U;  //初始
    }
    else if (sbus->ch[8] == 1695U)
    {
        sbus_state->ch_state[2] = 1U;  //下一档
    }
    //SD
    if (sbus -> ch[7] == 353U)
    {
        sbus_state->ch_state[3] = 0U;  //初始
    }
    else if (sbus->ch[7] == 1024U)
    {
        sbus_state->ch_state[3] = 1U;  //中
    }
    else if (sbus->ch[7] == 1695U)
    {
        sbus_state->ch_state[3] = 2U;  //最下一档
    }
}

/* -------------------------6月16日已测试，出现的问题是左侧摇杆上下方向可能处理得不是很好-----------------------*/

//手柄摇杆解析，只有一左上下是要差值转成加速度的，其他的会回弹的转成目标值就行
void Sbus_JoystickParse(struct SBUS_t *sbus, struct SBUS_joystick_t *sbus_joystick)
{
    
    //数据转化
    sbus_joystick ->ch_joystick[0] = sbus -> ch[3];  //左摇杆水平
    sbus_joystick ->ch_joystick[1] = sbus -> ch[2] - 353;  //左摇杆上下
    sbus_joystick ->ch_joystick[2] = sbus -> ch[0];  //右摇杆水平
    sbus_joystick ->ch_joystick[3] = sbus -> ch[1];  //右摇杆垂直
    
    //左摇杆上下数据的处理
    sbus_joystick ->error = sbus_joystick ->last_data - sbus_joystick ->ch_joystick[1];  //计算当前数据与上一次数据的差值
    sbus_joystick ->target[1] = (sbus_joystick ->error * 100 )/ 200;  //将差值转化为目标值，671是(1695-353)/2，目标值范围是-100到100

    //其他三个摇杆数据的处理
    
    sbus_joystick ->target[0] = (sbus_joystick ->ch_joystick[0] - 1024) * 100 / 671;  //左摇杆水平
    sbus_joystick ->target[2] = (sbus_joystick ->ch_joystick[2] - 1024) * 100 / 671;  //右摇杆水平
    sbus_joystick ->target[3] = (sbus_joystick ->ch_joystick[3] - 1024) * 100 / 671;  //右摇杆垂直

    //防止数据刷新太快，中间的差值太小
    if(sbus_joystick ->count <= 30000){
        sbus_joystick ->count += 1;
        return;
    }
    else{
        sbus_joystick ->last_data = sbus_joystick ->ch_joystick[1];  //降低更新的频率
        sbus_joystick ->count = 0;
    }
    
}


//有关遥控器的总函数
void SBUS_Process (struct SBUS_t *sbus, struct SBUS_State_t *sbus_state, struct SBUS_joystick_t *sbus_joystick)
{
    SbusParseTask(sbus_joystick);
    Sbus_JoystickParse(sbus, sbus_joystick);
    Sbus_SwitchStateParse(sbus, sbus_state);
}