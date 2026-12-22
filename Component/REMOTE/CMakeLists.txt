add_library(projectneo_remote STATIC remote.c)
add_library(projectneo::remote ALIAS projectneo_remote)
target_include_directories(projectneo_remote PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(projectneo_remote PUBLIC c_std_11)
