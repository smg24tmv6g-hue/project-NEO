cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME projectneo)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME}
        Component/ENCODE_WS2812/ws2812_encode.h
        Component/ENCODE_WS2812/ws2812_encode.c
        BSP/UART/bsp_uart.h
        BSP/UART/bsp_uart.c
        BSP/PWM/bsp_pwm.h
        BSP/PWM/bsp_pwm.c
        BSP/CAN/bsp_can.h
        BSP/CAN/bsp_can.c
        BSP/SPI/bsp_spi.h
        BSP/SPI/bsp_spi.c
        BSP/GPIO/bsp_gpio.h
        BSP/GPIO/bsp_gpio.c
        BSP/TIME/bsp_time.h
        BSP/TIME/bsp_time.c
        Module/BMI088/bmi088.h
        Module/BMI088/bmi088.c
        Module/BUZZER/buzzer.h
        Module/BUZZER/buzzer.c
        Module/LED/led.h
        Module/LED/led.c
        Module/REMOTE_UART/remote_uart.h
        Module/REMOTE_UART/remote_uart.c
        Core/Inc/FreeRTOSConfig.h
        Core/Src/freertos.c
        Component/Algorithm/PID/pid.h
        Component/Algorithm/PID/pid.c
        Component/MOTOR/Motor/motor.h
        Component/MOTOR/Motor/motor.c
        Component/MOTOR/Divers/GM6020/motor_gm6020.h
        Component/MOTOR/Divers/GM6020/motor_gm6020.c
        Component/MOTOR/Divers/GM6020/register_gm6020.h
        Component/MOTOR/Divers/GM6020/register_gm6020.c
        Component/Algorithm/Mahony/mahony.c
        Component/Algorithm/Mahony/mahony.h
        Component/REMOTE/remote.h
        Component/REMOTE/remote.c
        Application/app_safety/app_safety.c
        Application/app_safety/app_safety.h
        Module/IMU/imu.c
        Module/IMU/imu.h
        Application/app_types/app_types.h
        Application/app_init/app_init.c
        Application/app_init/app_init.h
        Application/app_cmd/app_cmd.c
        Application/app_cmd/app_cmd.h
        Application/app_tasks/app_tasks.c
        Application/app_tasks/app_tasks.h
        Application/app_tasks/motor_task.c
        Application/app_tasks/motor_task.h
)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
        Component/ENCODE_WS2812/ws2812_encode.c
        BSP/PWM/bsp_pwm.c
        BSP/UART/bsp_uart.c
        BSP/SPI/bsp_spi.c
        BSP/GPIO/bsp_gpio.c
        BSP/TIME/bsp_time.c
        Module/BMI088/bmi088.c
        Module/BUZZER/buzzer.c
        Module/LED/led.c
        Module/REMOTE_UART/remote_uart.c
        BSP/CAN/bsp_can.c
        Core/Src/freertos.c
        Component/Algorithm/PID/pid.c
        Component/Algorithm/Mahony/mahony.c
        Component/MOTOR/Divers/GM6020/register_gm6020.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        Application
        Application/app_tasks
        Application/app_init
        BSP/UART
        BSP/PWM
        BSP/SPI
        BSP/GPIO
        BSP/TIME
        Module/BMI088
        BSP/CAN
        Module/BUZZER
        Module/LED
        Module/REMOTE_UART
        Component/ENCODE_WS2812
        Core/Inc
        Component/Algorithm/PID
        Component/Algorithm/Mahony
        Component/MOTOR/Motor
        Component/MOTOR/Divers/GM6020
        Component/REMOTE
        Application/app_safety
        Module/IMU
        Application/app_cmd
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
        -u _printf_float
)
#解决_printf无法打印小数的问题