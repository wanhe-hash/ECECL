/*
    PromptTemplate 提示词模板工具类实现：
        1. 包含必要的头文件
        2. 定义提示词模板常量字符串
        3. 实现占位符替换辅助函数
        4. 实现buildPrompt静态方法：生成完整提示词
*/

// 包含必要的头文件
#include "PromptTemplate.h"
#include <log.h>
#include <stdexcept>

// 提示词模板占位符定义
static const std::string kExcelDataPlaceholder = "{excelData}";  //  EXCEL数据占位符
static const std::string kQuestionPlaceholder  = "{question}";   //  用户问题占位符

// 提示词模板常量字符串：包含角色设定、EXCEL数据、用户问题与输出要求四部分
static const std::string kPromptTemplate =
    "你是一个专业的数据分析助手，擅长根据EXCEL表格数据回答用户问题。\n"
    "以下是上传的EXCEL文件中指定worksheet的所有数据，第一行为标题，行间用换行符分隔，字段间用逗号分隔：\n"
    "<excelData>\n"
    "{excelData}\n"
    "</excelData>\n"
    "用户的问题是：\n"
    "<question>\n"
    "{question}\n"
    "</question>\n"
    "请根据上述EXCEL数据回答用户的问题，要求：\n"
    "1、只基于EXCEL数据中存在的内容进行回答，不要编造数据\n"
    "2、如果EXCEL数据中缺少回答问题所需的信息，请明确说明\n"
    "3、回答使用中文，条理清晰\n";

// 占位符替换辅助函数：将文本中出现的所有指定占位符全部替换为实际内容
//  text:       待替换的文本
//  placeholder: 占位符字符串，如{excelData}
//  content:    替换后的实际内容
//  返回值：替换完成后的字符串
static std::string replaceAllPlaceholders(const std::string& text,
                                          const std::string& placeholder,
                                          const std::string& content)
{
    std::string result = text;
    // 循环查找并替换所有出现的占位符，保证不残留
    size_t pos = result.find(placeholder);
    while (pos != std::string::npos) {
        result.replace(pos, placeholder.length(), content);
        // 从替换点继续向后查找，避免替换内容中包含占位符导致死循环
        pos = result.find(placeholder, pos + content.length());
    }
    return result;
}

// 生成完整提示词：将提示词模板中的占位符替换为实际内容
//  question:  用户问题
//  excelData: EXCEL序列化数据（行间用换行符分隔，字段间用逗号分隔，第一行为标题）
//  返回值：std::string，完整提示词字符串，供chatsdk调用大模型时使用
//  异常：question或excelData为空时抛出std::invalid_argument
std::string PromptTemplate::buildPrompt(const std::string& question, const std::string& excelData)
{
    try {
        // 1、参数校验：检查用户问题与EXCEL数据是否为空，为空则抛出异常
        if (question.empty()) {
            throw std::invalid_argument("用户问题question不能为空");
        }
        if (excelData.empty()) {
            throw std::invalid_argument("EXCEL数据excelData不能为空");
        }

        // 2、加载提示词模板常量字符串
        const std::string& promptTemplate = kPromptTemplate;

        // 3、占位符替换：将模板中的{excelData}与{question}全部替换为实际内容
        std::string fullPrompt = replaceAllPlaceholders(promptTemplate, kExcelDataPlaceholder, excelData);
        fullPrompt = replaceAllPlaceholders(fullPrompt, kQuestionPlaceholder, question);

        // 4、记录成功日志并返回完整提示词，供chatsdk调用大模型时使用
        bitelog::g_logger->info("生成提示词成功, 问题={}, EXCEL数据长度={}", question, excelData.size());
        return fullPrompt;
    } catch (const std::exception& e) {
        // 生成失败：记录错误日志并重新抛出，由调用方决定后续处理
        std::string errorMsg = e.what();
        bitelog::g_logger->error("生成提示词失败, 错误信息={}", errorMsg);
        throw;
    }
}
