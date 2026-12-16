# chat2ExcelEasy/source 模块构建脚本
# 构建 ExcelParser 解析库（ExcelParser解析器 + PromptTemplate提示词模板）与 Chat2ExcelServer HTTP服务器
#
# 说明：由根目录 CMakeLists.txt 通过 add_subdirectory(source) 引入，
#       OpenXLSX 依赖目标在根目录中已定义

# 脚手架日志库 bite_scaffold（已预构建安装：头文件/usr/include/bite_scaffold，静态库/usr/lib/libbite_scaffold.a）
# 注：不使用其自带的bite_scaffoldConfig.cmake，因其find_my_depends()会将依赖链接到使用方项目名目标上导致配置失败；
# bitelog日志模块实际只依赖spdlog与fmt，这里以IMPORTED目标方式直接引入
if(NOT TARGET bite_scaffold)
    add_library(bite_scaffold STATIC IMPORTED GLOBAL)
    set_target_properties(bite_scaffold PROPERTIES
        IMPORTED_LOCATION /usr/lib/libbite_scaffold.a
        INTERFACE_INCLUDE_DIRECTORIES /usr/include/bite_scaffold
    )
endif()

# ExcelParser 解析库（ExcelParser解析器 + PromptTemplate提示词模板）
# PromptTemplate使用bite_scaffold的bitelog日志，需链接bite_scaffold/spdlog/fmt
add_library(excel_parser ExcelParser.cc PromptTemplate.cc)
target_include_directories(excel_parser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(excel_parser PUBLIC OpenXLSX::OpenXLSX bite_scaffold spdlog fmt)

# ChatSDK 大模型交互SDK（源码位于 libSource/AIModelAcessTech/sdk，以子目录方式引入构建）
# 其CMakeLists定义ai_chat_sdk静态库，PUBLIC携带头文件路径与CPPHTTPLIB_OPENSSL_SUPPORT宏
set(CHAT_SDK_DIR /home/dev/workspace/libSource/AIModelAcessTech/sdk CACHE PATH "ChatSDK源码目录")
add_subdirectory(${CHAT_SDK_DIR} ${CMAKE_BINARY_DIR}/ai_chat_sdk)

# Chat2ExcelServer HTTP服务器（cpp-httplib为/usr/include下的头文件库）
# bite_scaffold的FUTIL文件操作依赖jsoncpp；sendMessage接口的JSON解析使用jsoncpp（头文件位于/usr/include/jsoncpp）
find_package(jsoncpp QUIET)
add_executable(chat2_excel_server Chat2ExcelServer.cpp main.cpp)
target_include_directories(chat2_excel_server PRIVATE /usr/include/jsoncpp)
# ai_chat_sdk已PUBLIC携带jsoncpp/spdlog/fmt/sqlite3/OpenSSL依赖，这里显式补充以便阅读
target_link_libraries(chat2_excel_server PRIVATE excel_parser ai_chat_sdk bite_scaffold spdlog fmt jsoncpp pthread)
