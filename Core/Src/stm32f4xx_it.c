/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "sbus.h"
#include "stm32f4xx_it.h"

/* External variables --------------------------------------------------------*/
extern UART_HandleTypeDef huart3;

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/

void NMI_Handler(void)
{
  while (1)
  {
  }
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

void MemManage_Handler(void)
{
  while (1)
  {
  }
}

void BusFault_Handler(void)
{
  while (1)
  {
  }
}

void UsageFault_Handler(void)
{
  while (1)
  {
  }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/******************************************************************************/

void USART3_IRQHandler(void)
{
  //读取 USART3 的状态寄存器（SR）以获取当前的中断状态，并将其保存在变量 sr 中。
  uint32_t sr = huart3.Instance->SR;
  //如果中断不是这几个中断条件触发的就直接退出中断函数
  if ((sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) == 0U)
  {
    return;
  }
  //从 USART3 的数据寄存器 DR 里取出当前收到的 1 个字节，只保留低 8 位，然后转成 uint8_t 类型
  uint8_t chr = (uint8_t)(huart3.Instance->DR & 0x00FFU);
  //如果发生了错误（如过载错误、噪声错误、帧错误或奇偶校验错误），则重置接收状态并退出中断函数。
  if ((sr & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
  {
    sbus_rx_head = 0U;
    sbus_rx_index = 0U;
    sbus_rx_sta = 0U;
    return;
  }
  //数据没搬运完成直接退出
  if (sbus_rx_sta != 0U)
  {
    return;
  }
  //没找到包头
  if (sbus_rx_head == 0U)
  {
    //查看当前接收到的字节是否是 SBUS 帧的起始字节（通常是 0x0F）。如果不是起始字节，则说明数据不合法，直接丢弃并退出中断函数。
    if (chr != SBUS_START_BYTE)
    {
      return;
    }

    sbus_rx_head = 1U;
    sbus_rx_index = 0U;
  }
  //将接收到的字节存储到 sbus_rx_buf 数组中，并将 sbus_rx_index 递增，以准备接收下一个字节。
  sbus_rx_buf[sbus_rx_index] = chr;
  sbus_rx_index++;

  if (sbus_rx_index >= SBUS_FRAME_LEN)
  {
    sbus_rx_index = 0U;
    sbus_rx_head = 0U;
    sbus_rx_sta = 1U;
  }
}
