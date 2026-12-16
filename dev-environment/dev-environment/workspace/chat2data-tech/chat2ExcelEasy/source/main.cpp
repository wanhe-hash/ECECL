/*
    Chat2ExcelEasy HTTP服务器入口：
        1. 设置日志等级为INFO，并初始化日志系统
        2. 创建并初始化服务器
        3. 启动服务器
        4. 等待前端界面连接
*/

// 包含必要的头文件
#include <log.h>
#include <ai_chat_sdk/util/myLog.h>
#include "Chat2ExcelServer.h"
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <thread>

// 从环境变量获取配置项（参考ChatServer中读取API密钥的实现）
//  key: 环境变量名
//  返回值：环境变量值，未设置时返回空字符串
static std::string getEnvVar(const std::string &key)
{
    const char *value = std::getenv(key.c_str());
    return value ? std::string(value) : "";
}

// 全局服务器指针：信号处理函数中需要访问服务器对象
static std::unique_ptr<Chat2ExcelServer> g_server;

// 信号处理函数：捕获Ctrl+C（SIGINT）信号，优雅停止服务器
//  signum: 捕获到的信号编号
static void SignalHandler(int signum)
{
    if (signum == SIGINT && g_server && g_server->IsRunning()) {
        // 停止服务器并回收线程资源
        g_server->StopServer();
    }
    // 刷新日志与stdout缓冲区，防止_Exit跳过缓冲落盘
    if (bitelog::g_logger) {
        bitelog::g_logger->flush();
    }
    fflush(stdout);
    // 退出进程
    std::_Exit(0);
}

// 程序入口：完成日志初始化、服务器创建、启动与等待
int main()
{
    // 日志文件路径：优先使用文档规定的/var/log/chat2ExcelEasy/server.log，
    // 若目录不可创建/不可写（如无root权限），则回退到当前工作目录下的log/server.log
    std::error_code ec;
    std::string logPath = "/var/log/chat2ExcelEasy/server.log";
    std::filesystem::create_directories("/var/log/chat2ExcelEasy", ec);
    if (!ec) {
        // 目录就绪后用一个探测文件检测是否可写
        std::filesystem::path probe = std::filesystem::path("/var/log/chat2ExcelEasy") / ".write_probe";
        std::ofstream ofs(probe);
        if (!ofs.is_open()) {
            ec = std::error_code(1, std::generic_category());
        } else {
            ofs.close();
            std::filesystem::remove(probe, ec);
        }
    }
    if (ec) {
        // /var/log不可创建或不可写，回退到本地log目录
        ec.clear();
        std::filesystem::create_directories("log", ec);
        logPath = "log/server.log";
        printf("警告: /var/log/chat2ExcelEasy 不可写, 日志回退到 %s\n", logPath.c_str());
    }

    // 1、设置日志等级为INFO，日志输出到服务器日志文件
    bitelog::log_settings settings;
    settings.level = 2;             //  INFO级别
    settings.path = logPath;        //  服务器日志文件路径
    bitelog::bitelog_init(settings);
    // 设置INFO级别及以上日志即时落盘，避免缓冲丢失
    if (bitelog::g_logger) {
        bitelog::g_logger->flush_on(spdlog::level::info);
    }

    INF("chat2ExcelEasy 服务器正在初始化...");

    // 初始化ChatSDK内部的日志器（参考ChatServer中bite::Logger::initLogger的用法），
    // ChatSDK的SQLite会话管理等模块依赖该日志器，不初始化会因空指针导致崩溃；SDK日志输出到stdout
    bite::Logger::initLogger("chat2ExcelEasy", "stdout", spdlog::level::info);

    // 注册SIGINT信号处理函数，保证Ctrl+C时服务器能优雅停止
    std::signal(SIGINT, SignalHandler);

    // 2、创建并初始化服务器：默认配置0.0.0.0:9000、4线程；deepseek API密钥从环境变量deepseek_apikey读取
    ServerConfig config;
    config.deepseekAPIKey = getEnvVar("deepseek_apikey");
    INF("deepseek API密钥: {}", config.deepseekAPIKey.empty() ? "未设置(发送消息接口将不可用)" : "已设置");
    g_server = std::make_unique<Chat2ExcelServer>(config);

    // 3、启动服务器（服务器在单独线程中后台运行）
    g_server->StartServer();

    // 检测服务器是否启动成功，若未运行则提示用户并退出
    if (!g_server->IsRunning()) {
        printf("错误: 服务器启动失败，请检查9000端口是否被占用\n");
        ERR("服务器启动失败，请检查端口占用情况, port=9000");
        return 1;
    }

    // 在终端显示服务器运行状态（日志已同时写入日志文件）
    const ServerConfig &cfg = g_server->GetConfig();
    printf("================ chat2ExcelEasy 服务器 ================\n");
    printf("运行状态: %s\n", g_server->IsRunning() ? "running" : "stopped");
    printf("监听地址: %s:%d\n", cfg.ip.c_str(), cfg.port);
    printf("工作线程: %d\n", cfg.threadCount);
    printf("日志文件: %s\n", logPath.c_str());
    printf("健康检查: http://127.0.0.1:%d/healthcheck\n", cfg.port);
    printf("按 Ctrl+C 停止服务器\n");
    printf("=======================================================\n");
    fflush(stdout);

    // 4、等待前端界面连接：主线程不退出，服务器在后台持续运行
    INF("服务器已就绪，等待前端界面连接... (Ctrl+C 停止服务器)");
    while (true) {
        // 主线程休眠，避免空转浪费CPU，服务器线程独立处理前端请求
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}
