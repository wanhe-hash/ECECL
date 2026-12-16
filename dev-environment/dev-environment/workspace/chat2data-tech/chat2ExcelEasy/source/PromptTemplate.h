/*
    PromptTemplate 提示词模板工具类：
        1. 防止头文件重复包含
        2. 包含必要的头文件
        3. 声明PromptTemplate工具类
        4. 提供buildPrompt静态方法：将EXCEL序列化数据与用户问题组装成完整提示词
*/

// 防止头文件重复包含
#pragma once

// 包含必要的头文件
#include <string>

// PromptTemplate提示词模板工具类：负责将解析后的EXCEL数据与用户问题组合，生成发送给大模型的完整提示词
class PromptTemplate {
    public:
        // 生成完整提示词：将提示词模板中的占位符替换为实际内容
        //  question:  用户问题
        //  excelData: EXCEL序列化数据（行间用换行符分隔，字段间用逗号分隔，第一行为标题）
        //  返回值：std::string，完整提示词字符串，供chatsdk调用大模型时使用
        //  异常：question或excelData为空时抛出std::invalid_argument
        static std::string buildPrompt(const std::string& question, const std::string& excelData);
};
