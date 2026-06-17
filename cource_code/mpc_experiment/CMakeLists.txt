cmake_minimum_required(VERSION 3.10)
project(MPC-experiment)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 编译emp-tool库
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/third_party/emp-tool ${CMAKE_BINARY_DIR}/emp-tool-build)
target_include_directories(emp-tool INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/emp-tool
)
# 编译emp-ot库
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/third_party/emp-ot ${CMAKE_BINARY_DIR}/emp-ot-build)
target_include_directories(emp-ot INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/emp-ot
)

include_directories(src)

# 生成config.h文件，注入路径信息
set(CONFIG_DIR "${CMAKE_BINARY_DIR}/config")
file(MAKE_DIRECTORY "${CONFIG_DIR}")
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config/config.h.in
    ${CONFIG_DIR}/config.h
)

function(add_executable_with_link name dir)
    add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${dir})
    target_link_libraries(${name} PRIVATE emp-tool) # emp-tool
    target_link_libraries(${name} PRIVATE emp-ot) # emp-ot
    target_include_directories(${name} PRIVATE "${CONFIG_DIR}")
endfunction()

# === Usage ===
add_executable_with_link(usage_net_io src/usage/usage_net_io.cpp)
add_executable_with_link(usage_net_io_multi_party src/usage/usage_net_io_multi_party.cpp)
add_executable_with_link(usage_prg src/usage/usage_prg.cpp)
add_executable_with_link(usage_aes src/usage/usage_aes.cpp)
add_executable_with_link(usage_ot src/usage/usage_ot.cpp)
add_executable_with_link(usage_hash src/usage/usage_hash.cpp)

# === experiment1 ===
# add_executable_with_link(beaver_triples_gen src/experiment1/beaver_triples_gen.cpp)
add_executable_with_link(checker1 src/experiment1/checker.cpp)

# === experiment2 ===
add_executable_with_link(checker2 src/experiment2/checker.cpp)

# === experiment3 ===
add_executable_with_link(checker3 src/experiment3/checker.cpp)

