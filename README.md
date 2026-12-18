# RM 梯队任务提交

## 任务列表

| 任务 | 工程目录 | 说明 |
|---|---|---|
| 任务一 · LED 周期任务 | [`LED/`](./LED) | STM32F103C8T6 + FreeRTOS，LED 每 500 ms 翻转一次（早期单 LED 练习版本） |
| 任务一 · 队列驱动串口接收解析 | [`UART_RecvTag/`](./UART_RecvTag) | 在 LED 周期任务基础上，基于消息队列驱动 DMA 串口接收与协议解析 |

---

## UART_RecvTag（任务一完整工程）

### 功能说明

- 主控：STM32F103C8T6（LQFP48）
- 操作系统：FreeRTOS（CMSIS-RTOS V2）
- LED 周期任务 `LEDTask`：PB15 推挽输出，使用 `osDelayUntil()` 保持约 500 ms 的固定周期翻转一次（完整亮灭周期约 1 s）
- 串口：USART1，PA9 为 TX、PA10 为 RX，115200 8N1，使用 DMA 接收
- 事件任务 `UartEventTask`：阻塞等待消息队列；收到消息后取出接收数据，校验帧格式与 CRC16，解析 `speed`、`position`、`current` 三个量并更新对应变量；队列为空时进入阻塞等待，让出 CPU

### 中断与任务分工

接收中断回调 `HAL_UARTEx_RxEventCallback` 中**只做**三件事：把本批接收长度与数据副本拷贝成一条消息入队、重新武装 DMA 接收；**不在中断中解包、做 CRC 校验或更新反馈变量**。协议解析全部交给串口事件任务完成。

| 对比内容 | 周期任务 LEDTask | 事件任务 UartEventTask |
|---|---|---|
| 执行依据 | 到达下一个计划执行时间 | 队列中有接收消息 |
| 没有工作时 | 阻塞等待下一周期 | 阻塞等待队列消息 |
| 典型用途 | LED 指示、周期采样、控制计算 | 串口数据解析 |

### 通信协议

采用固定长度二进制帧，每帧 **20 字节**，三个量均为 **32 位 `float`**，按**小端**字节序发送：

```
AA 55 | CMD | LEN | speed(4B) | position(4B) | current(4B) | CRC_L CRC_H | 0D 0A
 帧头   命令  长度     转速          位置           电流           CRC16        帧尾
```

- 帧头：`AA 55`；帧尾：`0D 0A`
- `speed`、`position`、`current` 均为小端 32 位 float
- CRC16 校验前 18 字节（标准 RM CRC16，多项式 0x11021，初值 0xFFFF）

示例：`speed = 100.0 rpm`、`position = 90.0 °`、`current = 1.5 A`

```
AA 55 | 01 | 0C | 00 00 C8 42 | 00 00 B4 42 | 00 00 C0 3F | CRC_L CRC_H | 0D 0A
```

### 编译与烧录

工程使用 STM32CubeMX 生成，构建系统为 CMake + Ninja，工具链为 `arm-none-eabi-gcc`。

```bash
cd UART_RecvTag
cmake --preset Debug
cmake --build --preset Debug
```

编译产物位于 `UART_RecvTag/build/Debug/`，该目录已由 `UART_RecvTag/.gitignore` 忽略，不纳入提交。

### 文件结构

```text
UART_RecvTag/
|   .clangd
|   .gitignore
|   .mxproject
|   CMakeLists.txt
|   CMakePresets.json
|   RM_Task.ioc
|   startup_stm32f103xb.s
|   STM32F103xx_FLASH.ld
|
+---.settings
|       bundles-lock.store.json
|       bundles.store.json
|       ide.store.json
|
+---.vscode
|       c_cpp_properties.json
|       settings.json
|
+---cmake
|   |   gcc-arm-none-eabi.cmake
|   |   starm-clang.cmake
|   |
|   \---stm32cubemx
|           CMakeLists.txt
|
+---Core
|   +---Inc
|   |       CRC8_CRC16.h
|   |       dma.h
|   |       FreeRTOSConfig.h
|   |       gpio.h
|   |       main.h
|   |       stm32f1xx_hal_conf.h
|   |       stm32f1xx_it.h
|   |       usart.h
|   |
|   \---Src
|           CRC8_CRC16.c
|           dma.c
|           freertos.c
|           gpio.c
|           main.c
|           stm32f1xx_hal_msp.c
|           stm32f1xx_hal_timebase_tim.c
|           stm32f1xx_it.c
|           syscalls.c
|           sysmem.c
|           system_stm32f1xx.c
|           usart.c
|
+---Drivers
|   +---CMSIS
|   |   |   LICENSE.txt
|   |   |
|   |   +---Device
|   |   |   \---ST
|   |   |       \---STM32F1xx
|   |   |           |   LICENSE.txt
|   |   |           |
|   |   |           +---Include
|   |   |           |       stm32f103xb.h
|   |   |           |       stm32f1xx.h
|   |   |           |       system_stm32f1xx.h
|   |   |           |
|   |   |           \---Source
|   |   |               \---Templates
|   |   \---Include
|   |           cmsis_armcc.h
|   |           cmsis_armclang.h
|   |           cmsis_compiler.h
|   |           cmsis_gcc.h
|   |           cmsis_iccarm.h
|   |           cmsis_version.h
|   |           core_armv8mbl.h
|   |           core_armv8mml.h
|   |           core_cm0.h
|   |           core_cm0plus.h
|   |           core_cm1.h
|   |           core_cm23.h
|   |           core_cm3.h
|   |           core_cm33.h
|   |           core_cm4.h
|   |           core_cm7.h
|   |           core_sc000.h
|   |           core_sc300.h
|   |           mpu_armv7.h
|   |           mpu_armv8.h
|   |           tz_context.h
|   |
|   \---STM32F1xx_HAL_Driver
|       |   LICENSE.txt
|       |
|       +---Inc
|       |   |   stm32f1xx_hal.h
|       |   |   stm32f1xx_hal_cortex.h
|       |   |   stm32f1xx_hal_def.h
|       |   |   stm32f1xx_hal_dma.h
|       |   |   stm32f1xx_hal_dma_ex.h
|       |   |   stm32f1xx_hal_exti.h
|       |   |   stm32f1xx_hal_flash.h
|       |   |   stm32f1xx_hal_flash_ex.h
|       |   |   stm32f1xx_hal_gpio.h
|       |   |   stm32f1xx_hal_gpio_ex.h
|       |   |   stm32f1xx_hal_pwr.h
|       |   |   stm32f1xx_hal_rcc.h
|       |   |   stm32f1xx_hal_rcc_ex.h
|       |   |   stm32f1xx_hal_tim.h
|       |   |   stm32f1xx_hal_tim_ex.h
|       |   |   stm32f1xx_hal_uart.h
|       |   |   stm32f1xx_ll_bus.h
|       |   |   stm32f1xx_ll_cortex.h
|       |   |   stm32f1xx_ll_dma.h
|       |   |   stm32f1xx_ll_exti.h
|       |   |   stm32f1xx_ll_gpio.h
|       |   |   stm32f1xx_ll_pwr.h
|       |   |   stm32f1xx_ll_rcc.h
|       |   |   stm32f1xx_ll_system.h
|       |   |   stm32f1xx_ll_usart.h
|       |   |   stm32f1xx_ll_utils.h
|       |   |
|       |   \---Legacy
|       |           stm32_hal_legacy.h
|       |
|       \---Src
|               stm32f1xx_hal.c
|               stm32f1xx_hal_cortex.c
|               stm32f1xx_hal_dma.c
|               stm32f1xx_hal_exti.c
|               stm32f1xx_hal_flash.c
|               stm32f1xx_hal_flash_ex.c
|               stm32f1xx_hal_gpio.c
|               stm32f1xx_hal_gpio_ex.c
|               stm32f1xx_hal_pwr.c
|               stm32f1xx_hal_rcc.c
|               stm32f1xx_hal_rcc_ex.c
|               stm32f1xx_hal_tim.c
|               stm32f1xx_hal_tim_ex.c
|               stm32f1xx_hal_uart.c
|
\---Middlewares
    \---Third_Party
        \---FreeRTOS
            \---Source
                |   croutine.c
                |   event_groups.c
                |   LICENSE
                |   list.c
                |   queue.c
                |   stream_buffer.c
                |   tasks.c
                |   timers.c
                |
                +---CMSIS_RTOS_V2
                |       cmsis_os.h
                |       cmsis_os2.c
                |       cmsis_os2.h
                |       freertos_mpool.h
                |       freertos_os2.h
                |
                +---include
                |       croutine.h
                |       deprecated_definitions.h
                |       event_groups.h
                |       FreeRTOS.h
                |       list.h
                |       message_buffer.h
                |       mpu_prototypes.h
                |       mpu_wrappers.h
                |       portable.h
                |       projdefs.h
                |       queue.h
                |       semphr.h
                |       StackMacros.h
                |       stack_macros.h
                |       stream_buffer.h
                |       task.h
                |       timers.h
                |
                \---portable
                    +---GCC
                    |   \---ARM_CM3
                    |           port.c
                    |           portmacro.h
                    |
                    \---MemMang
                            heap_4.c
```

---

## LED（早期单 LED 练习版本）

- 主控：STM32F103C8T6（LQFP48）
- LED 引脚：PB15，推挽输出，初始低电平
- 串口：USART1，PA9 为 TX、PA10 为 RX
- 系统时钟：HSE 8 MHz，PLL 9 倍频，SYSCLK 为 72 MHz
- 操作系统：FreeRTOS（CMSIS-RTOS V2）
- `LEDTask` 使用 `osDelayUntil()` 保持约 500 ms 的固定周期，翻转 PB15，并通过 `printf()` 输出翻转次数、实际间隔和系统节拍
