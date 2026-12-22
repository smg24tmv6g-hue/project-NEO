add_library(projectneo_ws2812 STATIC ws2812_encode.c)
add_library(projectneo::ws2812 ALIAS projectneo_ws2812)
target_include_directories(projectneo_ws2812 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(projectneo_ws2812 PUBLIC c_std_11)
