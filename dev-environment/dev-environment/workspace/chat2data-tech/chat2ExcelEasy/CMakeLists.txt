# chat2ExcelEasy：简易 chat2Excel 系统
# 构建 ExcelParser 解析库（ExcelParser解析器 + PromptTemplate提示词模板）、
# Chat2ExcelServer HTTP服务器、gtest 单元测试和测试数据生成器
#
# 使用方法：
#   cmake -S . -B build
#   cmake --build build
#   cd build && ctest
#   ./build/chat2_excel_server   # 启动HTTP服务器（0.0.0.0:9000）

cmake_minimum_required(VERSION 3.15)
project(chat2ExcelEasy LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 统一将可执行文件输出到 build 根目录，便于 ./build/xxx 直接运行
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# OpenXLSX 源码目录，默认使用工作区同级布局，可通过 -DOPENXLSX_DIR=xxx 覆盖
set(OPENXLSX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../libSource/OpenXLSX" CACHE PATH "OpenXLSX source directory")

# 关闭 OpenXLSX 自带的示例、测试与文档，只编译库本身
set(OPENXLSX_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(OPENXLSX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(OPENXLSX_CREATE_DOCS OFF CACHE BOOL "" FORCE)
add_subdirectory(${OPENXLSX_DIR} ${CMAKE_BINARY_DIR}/OpenXLSX)

# source 模块：ExcelParser 解析库（ExcelParser解析器 + PromptTemplate提示词模板）与 Chat2ExcelServer HTTP服务器
add_subdirectory(source)

# 测试
enable_testing()
find_package(GTest REQUIRED)

# 测试数据生成器：生成 test/ExcelParserTest 下的 test_data.xlsx 与 invalid.xlsx
add_executable(gen_test_xlsx test/ExcelParserTest/gen_test_xlsx.cc)
target_link_libraries(gen_test_xlsx PRIVATE OpenXLSX::OpenXLSX)

# ExcelParser 单元测试
add_executable(ExcelParserTest test/ExcelParserTest/ExcelParserTest.cc)
target_link_libraries(ExcelParserTest PRIVATE excel_parser GTest::gtest GTest::gtest_main pthread)

include(GoogleTest)
gtest_discover_tests(ExcelParserTest)
