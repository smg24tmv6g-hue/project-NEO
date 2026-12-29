add_library(projectneo_motor STATIC
    Motor/motor.c
    Divers/GM6020/motor_gm6020.c
    Divers/GM6020/register_gm6020.c)
add_library(projectneo::motor ALIAS projectneo_motor)
target_include_directories(projectneo_motor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Motor
    ${CMAKE_CURRENT_SOURCE_DIR}/Divers/GM6020)
target_compile_features(projectneo_motor PUBLIC c_std_11)
