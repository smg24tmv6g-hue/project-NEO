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
        BSP/LED/bsp_led.h
        BSP/LED/bsp_led.c
        BSP/BUZZER/bsp_buzzer.h
        BSP/BUZZER/bsp_buzzer.c
        BSP/CAN/bsp_can.h
        BSP/CAN/bsp_can.c
        BSP/IMU/bsp_imu.h
        BSP/IMU/bsp_imu.c
        Core/Inc/FreeRTOSConfig.h
        Core/Src/freertos.c
        Component/Algorithm/PID/pid.h
        Component/Algorithm/PID/pid.c
        Component/GM6020/gm6020.h
        Component/GM6020/gm6020.c
        Component/Algorithm/ATTITUDE/attitude.c
        Component/Algorithm/ATTITUDE/attitude.h
        Component/REMOTE/remote.h
        Component/REMOTE/remote.c
        Application/app_control/app_control.c
        Application/app_control/app_control.h
        Application/app_control/app_cmd.c
        Application/app_control/app_cmd.h
        Application/app_tasks/app_tasks.c
        Application/app_tasks/app_tasks.h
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
        BSP/LED/bsp_led.c
        BSP/UART/bsp_uart.c
        BSP/BUZZER/bsp_buzzer.c
        BSP/IMU/bsp_imu.c
        BSP/CAN/bsp_can.c
        Core/Src/freertos.c
        Component/Algorithm/PID/pid.c
        Component/Algorithm/ATTITUDE/attitude.c
        Component/GM6020/gm6020.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        Application
        Application/app_tasks
        BSP/LED
        BSP/UART
        BSP/IMU
        BSP/CAN
        BSP/BUZZER
        Component/ENCODE_WS2812
        Core/Inc
        Component/Algorithm/PID
        Component/Algorithm/ATTITUDE
        Component/GM6020
        Component/REMOTE
        Application/app_control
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