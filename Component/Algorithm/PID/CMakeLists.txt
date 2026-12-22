add_library(projectneo_pid STATIC pid.c)
add_library(projectneo::pid ALIAS projectneo_pid)
target_include_directories(projectneo_pid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(projectneo_pid PUBLIC c_std_11)
