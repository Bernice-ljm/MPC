cmake_minimum_required (VERSION 3.10)
project (emp-ot)
set(NAME "emp-ot")

# 直接指定 emp-tool 的路径（假设 emp-ot 和 emp-tool 在同一级目录）
set(CMAKE_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/../emp-tool")
include(${CMAKE_FOLDER}/cmake/emp-base.cmake)

# Installation
install(FILES cmake/emp-ot-config.cmake DESTINATION cmake/)
install(DIRECTORY emp-ot DESTINATION include/)

add_library(${NAME} INTERFACE)

