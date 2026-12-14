/*----------------------------------------------------------------------------
 * Copyright (c) Huawei Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: Timer Driver Initialization Implementation
 * Author: Huawei LiteOS Team
 * Create: 2021-03-20
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice, this list of
 * conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list
 * of conditions and the following disclaimer in the documentation and/or other materials
 * provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific prior written
 * permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * --------------------------------------------------------------------------- */

#include "queue.h"
#include "los_queue.h"
#include "usart.h"

UINT32 g_queueId_uart0 = 0;
UINT32 g_queueId_uart1 = 0;
UINT32 g_queueId_uart2 = 0;
UINT32 g_queueId_uart3 = 0;
UINT32 g_queueId_uart4 = 0;
UINT32 g_queueId_uart5 = 0;
UINT32 g_queueId_uart6 = 0;

void QueueInit(void)
{
  UINT32 ret = LOS_OK;
  // 空气质量传感器MS-VOC-V4
  ret = LOS_QueueCreate("uart0", DEFAULT_QUEUE_SIZE, &g_queueId_uart0, 0, DEFAULT_QUEUE_BUF_LEN);
 if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART0 QueueCreate failed!\n");
  }
  // 甲醛传感器SC11-CH2O
  ret = LOS_QueueCreate("uart1", DEFAULT_QUEUE_SIZE, &g_queueId_uart1, 0, DEFAULT_QUEUE_BUF_LEN);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART1 QueueCreate failed!\n");
  }
  // 红外二氧化碳传感器CM1106S
  ret = LOS_QueueCreate("uart2", DEFAULT_QUEUE_SIZE, &g_queueId_uart2, 0, DEFAULT_QUEUE_BUF_LEN);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART2 QueueCreate failed!\n");
  }
  // 激光粉尘传感器PM2012S
  ret = LOS_QueueCreate("uart3", DEFAULT_QUEUE_SIZE, &g_queueId_uart3, 0, DEFAULT_QUEUE_BUF_LEN);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART3 QueueCreate failed!\n");
  }
  // RS485串口通讯
  ret = LOS_QueueCreate("uart4", DEFAULT_QUEUE_SIZE, &g_queueId_uart4, 0, MODBUS_QUEUE_BUF_LEN);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART4 QueueCreate failed!\n");
  }
  // esp32c3串口通讯
  ret = LOS_QueueCreate("uart5", DEFAULT_QUEUE_SIZE, &g_queueId_uart5, 0, AT_QUEUE_BUF_LEN);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART5 QueueCreate failed!\n");
  }
  // 屏幕MCU串口通讯
  ret = LOS_QueueCreate("uart6", DEFAULT_QUEUE_SIZE, &g_queueId_uart6, 0, AT_QUEUE_BUF_LEN);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "UART6 QueueCreate failed!\n");
  }

}

UINT32 QueueRecv(UINT32 queueId, VOID *bufferAddr, UINT32 *bufferSize) {
  return LOS_QueueReadCopy(queueId, bufferAddr, bufferSize, LOS_WAIT_FOREVER);
}

UINT32 QueueSend(UINT32 queueId, VOID *bufferAddr, UINT32 bufferSize) {
  return LOS_QueueWriteCopy(queueId, bufferAddr, bufferSize, 0);
}
