add_library(projectneo_gm6020 STATIC gm6020.c)
add_library(projectneo::gm6020 ALIAS projectneo_gm6020)
target_include_directories(projectneo_gm6020 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(projectneo_gm6020 PUBLIC c_std_11)
