cmake_minimum_required(VERSION 3.20)
project(projectneo_host_tests LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

enable_testing()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

#组件target 测试和外部复用都用这个
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Component/REMOTE          ${CMAKE_CURRENT_BINARY_DIR}/component_remote)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Component/GM6020          ${CMAKE_CURRENT_BINARY_DIR}/component_gm6020)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Component/MOTOR           ${CMAKE_CURRENT_BINARY_DIR}/component_motor)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Component/Algorithm/PID   ${CMAKE_CURRENT_BINARY_DIR}/component_pid)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Component/Algorithm/ATTITUDE ${CMAKE_CURRENT_BINARY_DIR}/component_attitude)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Component/ENCODE_WS2812   ${CMAKE_CURRENT_BINARY_DIR}/component_ws2812)

#app_safety独立于控制策略
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Application/app_safety ${CMAKE_CURRENT_BINARY_DIR}/app_safety)

#app_cmd用到remote和app_control
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../Application/app_control  ${CMAKE_CURRENT_BINARY_DIR}/application)

if(NOT MSVC)
    find_library(MATH_LIBRARY m)
endif()

function(projectneo_add_host_test name source)
    add_executable(${name} ${source})
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${name} PRIVATE -Wall -Wextra)
    endif()
    if(MATH_LIBRARY)
        target_link_libraries(${name} PRIVATE ${MATH_LIBRARY})
    endif()
    add_test(NAME ${name} COMMAND ${name})
endfunction()

projectneo_add_host_test(pid_test test_pid.c)
target_link_libraries(pid_test PRIVATE projectneo::pid)

projectneo_add_host_test(attitude_test test_attitude.c)
target_link_libraries(attitude_test PRIVATE projectneo::attitude)

projectneo_add_host_test(gm6020_test test_gm6020.c)
target_link_libraries(gm6020_test PRIVATE projectneo::gm6020)

projectneo_add_host_test(motor_test test_motor.c)
target_link_libraries(motor_test PRIVATE projectneo::motor)

projectneo_add_host_test(remote_test test_remote.c)
target_link_libraries(remote_test PRIVATE projectneo::remote)

projectneo_add_host_test(ws2812_test test_ws2812.c)
target_link_libraries(ws2812_test PRIVATE projectneo::ws2812)

projectneo_add_host_test(app_safety_test test_app_safety.c)
target_link_libraries(app_safety_test PRIVATE projectneo::app_safety)

projectneo_add_host_test(app_cmd_test test_app_cmd.c)
target_link_libraries(app_cmd_test PRIVATE projectneo::app_cmd)

projectneo_add_host_test(app_control_test test_app_control.c)
target_link_libraries(app_control_test PRIVATE projectneo::app_control)
