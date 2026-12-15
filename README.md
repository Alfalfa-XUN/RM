# RM 梯队任务提交

## 任务列表

| 任务 | 工程目录 | 说明 |
|---|---|---|
| LED 闪烁 | [`LED/`](./LED) | STM32F103C8T6 + FreeRTOS，LED 每 500 ms 翻转一次，并通过 USART1 输出运行信息 |

## LED 任务

### 功能说明

- 主控：STM32F103C8T6（LQFP48）
- LED 引脚：PB15，推挽输出，初始低电平
- 串口：USART1，PA9 为 TX、PA10 为 RX
- 系统时钟：HSE 8 MHz，PLL 9 倍频，SYSCLK 为 72 MHz
- 操作系统：FreeRTOS（CMSIS-RTOS V2）
- `LEDTask` 使用 `osDelayUntil()` 保持约 500 ms 的固定周期，翻转 PB15，并通过 `printf()` 输出翻转次数、实际间隔和系统节拍
- `EventTask` 为低优先级任务，当前仅周期延时

### 编译与烧录

工程使用 STM32CubeMX 6.18.1 生成，构建系统为 CMake + Ninja，工具链为 `arm-none-eabi-gcc`。

```bash
cd LED
cmake --preset Debug
cmake --build --preset Debug
```

编译产物位于 `LED/build/Debug/`，该目录已由 `LED/.gitignore` 忽略，不纳入提交。

### 文件结构

```text
LED/
|   .clangd
|   .gitignore
|   .mxproject
|   CMakeLists.txt
|   CMakePresets.json
|   LED.ioc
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
|   |       dma.h
|   |       FreeRTOSConfig.h
|   |       gpio.h
|   |       main.h
|   |       stm32f1xx_hal_conf.h
|   |       stm32f1xx_it.h
|   |       usart.h
|   |
|   \---Src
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
