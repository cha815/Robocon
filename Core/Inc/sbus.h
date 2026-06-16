#ifndef SBUS_H
#define SBUS_H

#include <stdint.h>

#define SBUS_FRAME_LEN 25U
#define SBUS_START_BYTE 0x0FU

extern volatile uint8_t sbus_rx_head;
extern volatile uint8_t sbus_rx_sta;
extern volatile uint8_t sbus_rx_index;
extern volatile uint8_t sbus_rx_buf[SBUS_FRAME_LEN];

struct SBUS_t {
    uint8_t head;
    uint16_t ch[16];
    uint8_t flag;
    uint8_t end;
};

struct SBUS_State_t {
    uint8_t ch_state[4];  //每个通道的状态：0-低位，1-中位，2-高位
};

struct SBUS_joystick_t {
    uint16_t ch_joystick[4];  //每个通道的值 353-1695
    int16_t target[4];  //每个通道的目标值，经过处理后的值 (-100到100)
    int16_t error;
    uint16_t last_data;  //上一次的原始数据
    uint16_t count;
};  

extern struct SBUS_t sbus;
extern struct SBUS_State_t sbus_state;
extern struct SBUS_joystick_t sbus_joystick;

void SbusRxInit(void);
void SbusParseTask(struct SBUS_joystick_t *sbus_joystick);
void Sbus_SwitchStateParse(struct SBUS_t *sbus, struct SBUS_State_t *sbus_state);
void Sbus_JoystickParse(struct SBUS_t *sbus, struct SBUS_joystick_t *sbus_joystick);
void SBUS_Process (struct SBUS_t *sbus, struct SBUS_State_t *sbus_state, struct SBUS_joystick_t *sbus_joystick);

#endif /* SBUS_H */
