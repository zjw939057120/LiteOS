/*----------------------------------------------------------------------------
 * Copyright (c) Huawei Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: User Task Implementation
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

#include "gpio.h"
#include "i2c.h"
#include "los_task_pri.h"
#include "modbus.h"
#include "queue.h"
#include "sensor.h"
#include "usart.h"
#include "dog.h"
#include "esp32c3.h"

#define TASK_DELAY 1000
#define TASK_SENSOR_DELAY 800

UINT32 g_UartTaskId = 0;
UINT32 g_RecvUsart0TaskId = 0;
UINT32 g_RecvUsart1TaskId = 0;
UINT32 g_RecvUsart2TaskId = 0;
UINT32 g_RecvUsart3TaskId = 0;
UINT32 g_RecvUsart4TaskId = 0;
UINT32 g_RecvUsart5TaskId = 0;
UINT32 g_RecvUsart6TaskId = 0;
UINT32 g_RTTTaskId = 0;


UINT32 SensorTaskEntry(VOID) {
  UINT32 index = 0;
  // 初始化看门狗
  FwdgtInit();
  // 初始化GPIO
  GpioInit();
  // 初始化UART
  UsartInit();
  // 初始化I2C
  I2cInit();
  // 初始化AHT30温度湿度传感器
  Aht30Init();

  while (true) {
    // 读取温度湿度传感器数据
    if (Aht30Read() == 0) {
      if (index % 60 == 0) {
        SEGGER_RTT_printf(0, "%s AHT30: Temp=%d, Humi=%d\n", __func__, g_sensor.TEMP,
                          g_sensor.RH);
      }
    }

    LOS_TaskDelay(TASK_SENSOR_DELAY);
    // 空气质量传感器MS-VOC-V4
    Usart0Req();
    LOS_TaskDelay(TASK_SENSOR_DELAY);
    // 甲醛传感器SC11-CH2O
    Usart1Req();
    LOS_TaskDelay(TASK_SENSOR_DELAY);
    // 红外二氧化碳传感器CM1106S
    Usart2Req();
    LOS_TaskDelay(TASK_SENSOR_DELAY);
    // 激光粉尘传感器PM2012SE
    Usart3Req();
    LOS_TaskDelay(TASK_SENSOR_DELAY);
    // 发送传感器数据到ESP32C3
    SendSensorToESPC3();
    // 看门狗喂狗
    FwdgtReload();
    index++;
  }
  return 0;
}

UINT32 RecvUsart0TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[DEFAULT_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = DEFAULT_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart0, buff, &recvLen);
    // SEGGER_RTT_printf_hex(buff, recvLen);
    if (ret != 0 || recvLen != TVOC_Sensor_Data_Length ||
        buff[0] != TVOC_Sensor_Data_Header) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }

    // SEGGER_RTT_printf_hex(buff, recvLen);
    DecodeSensorDataTVOC(buff, &g_sensor);

    if (index % 60 == 0) {
      SEGGER_RTT_printf(0, "%s recvLen = %d, ret = %d, TVOC = %d\n", __func__,
                        recvLen, ret, g_sensor.TVOC);
    }

    index++;
  }
  return 0;
}

UINT32 RecvUsart1TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[DEFAULT_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = DEFAULT_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart1, buff, &recvLen);
    if (ret != 0 || recvLen != CH2O_Sensor_Data_Length ||
        buff[0] != CH2O_Sensor_Data_Header) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }

    // SEGGER_RTT_printf_hex(buff, recvLen);
    DecodeSensorDataCH2O(buff, &g_sensor);
    if (index % 60 == 0) {
      SEGGER_RTT_printf(0, "%s recvLen = %d, ret = %d, CH2O = %d\n", __func__,
                        recvLen, ret, g_sensor.CH2O);
    }
    index++;
  }
  return 0;
}

UINT32 RecvUsart2TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[DEFAULT_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = DEFAULT_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart2, buff, &recvLen);
    if (ret != 0 || recvLen != CO2_Sensor_Data_Length ||
        buff[0] != CO2_Sensor_Data_Header) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }

    // SEGGER_RTT_printf_hex(buff, recvLen);
    DecodeSensorDataCO2(buff, &g_sensor);
    if (index % 60 == 0) {
      SEGGER_RTT_printf(0, "%s recvLen = %d, ret = %d, CO2 = %d\n", __func__,
                        recvLen, ret, g_sensor.CO2);
    }
    index++;
  }
  return 0;
}

UINT32 RecvUsart3TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[DEFAULT_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = DEFAULT_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart3, buff, &recvLen);
    if (ret != 0 || recvLen != PM_Sensor_Data_Length ||
        buff[0] != PM_Sensor_Data_Header) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }

    // SEGGER_RTT_printf_hex(buff, recvLen);
    DecodeSensorDataPM10(buff, &g_sensor);
    DecodeSensorDataPM25(buff, &g_sensor);
    DecodeSensorDataPM100(buff, &g_sensor);
    if (index % 60 == 0) {
      SEGGER_RTT_printf(0,
                        "%s recvLen = %d, ret = %d, PM10 = "
                        "%d, PM25 = %d, PM100 = %d\n",
                        __func__, recvLen, ret, g_sensor.PM10, g_sensor.PM25,
                        g_sensor.PM100);
    }
    index++;
  }
  return 0;
}

UINT32 RecvUsart4TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[MODBUS_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = MODBUS_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart4, buff, &recvLen);
    if (ret != 0) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }
    // SEGGER_RTT_printf_hex(buff, recvLen);
    if (recvLen >= 4 && buff[0] == 'A' && buff[1] == 'T' && buff[recvLen - 2] == '\r' && buff[recvLen - 1] == '\n') {
      // AT 数据
      buff[recvLen] = '\0';
      ATRequestHandle(buff, recvLen, false);
    } else if (recvLen == 8) {
      // ModbusReq 数据
      ModbusHandle(buff, recvLen, &g_modbus);
    }
    if (index % 60 == 0) {
      SEGGER_RTT_printf(
          0,
          "%s recvLen = %d, ret = %d\n",
          __func__, recvLen, ret);
    }
    index++;
  }
  return 0;
}
UINT32 RecvUsart5TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[AT_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = AT_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart5, buff, &recvLen);
    if (ret != 0) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }
    // SEGGER_RTT_printf_hex(buff, recvLen);
    buff[recvLen] = '\0';
    ATResponseHandle(buff, recvLen);
    if (index % 60 == 0) {
      SEGGER_RTT_printf(0, "%s recvLen = %d, ret = %d\n", __func__, recvLen,
                        ret);
    }
    index++;
  }
  return 0;
}

UINT32 RecvUsart6TaskEntry(VOID) {
  UINT32 index = 0;
  UINT8 buff[AT_QUEUE_BUF_LEN];
  UINT32 recvLen = 0;
  UINT32 ret = 0;
  while (1) {
    recvLen = AT_QUEUE_BUF_LEN;
    ret = QueueRecv(g_queueId_uart6, buff, &recvLen);
    if (ret != 0) {
      LOS_TaskDelay(TASK_DELAY);
      continue;
    }
    // SEGGER_RTT_printf_hex(buff, recvLen);
    if (recvLen >= 4 && buff[0] == 'A' && buff[1] == 'T' && buff[recvLen - 2] == '\r' && buff[recvLen - 1] == '\n') {
      // AT 数据
      buff[recvLen] = '\0';
      ATRequestHandle(buff, recvLen, true);
    } else if (recvLen == 8) {
      // ModbusReq 数据
      ModbusHandle(buff, recvLen, &g_modbus_hmi);
    }
    if (index % 60 == 0) {
      SEGGER_RTT_printf(
          0,
          "%s recvLen = %d, ret = %d\n",
          __func__, recvLen, ret);
    }
    index++;
  }
  return 0;
}

UINT32 SensorTaskCreate(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)SensorTaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "SensorTask";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_UartTaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "SensorTaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart0Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));

  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart0TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart0Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart0TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart0TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart1Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart1TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart1Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart1TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart1TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart2Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart2TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart2Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart2TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart2TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart3Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart3TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart3Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart3TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart3TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart4Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart4TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart4Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart4TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart4TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart5Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart5TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart5Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart5TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart5TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

UINT32 RecvUsart6Create(VOID) {
  TSK_INIT_PARAM_S uartTask;
  memset_s(&uartTask, sizeof(TSK_INIT_PARAM_S), 0, sizeof(TSK_INIT_PARAM_S));
  
  uartTask.pfnTaskEntry = (TSK_ENTRY_FUNC)RecvUsart6TaskEntry;
  uartTask.uwStackSize = LOSCFG_BASE_CORE_TSK_DEFAULT_STACK_SIZE;
  uartTask.pcName = "RecvUsart6Task";
  uartTask.usTaskPrio = LOSCFG_BASE_CORE_TSK_DEFAULT_PRIO;
  uartTask.uwResved = LOS_TASK_STATUS_DETACHED;
  INT32 ret = LOS_TaskCreate(&g_RecvUsart6TaskId, &uartTask);
  if(ret != LOS_OK)
  {
    SEGGER_RTT_printf(0, "RecvUsart6TaskCreate TaskCreate failed!\n");
  }
  return ret;
}

VOID app_init(VOID) {
  QueueInit();
  SensorTaskCreate();
  RecvUsart0Create();
  RecvUsart1Create();
  RecvUsart2Create();
  RecvUsart3Create();
  RecvUsart4Create();
  RecvUsart5Create();
  RecvUsart6Create();
  SEGGER_RTT_printf(0, "app init!\n");
}
