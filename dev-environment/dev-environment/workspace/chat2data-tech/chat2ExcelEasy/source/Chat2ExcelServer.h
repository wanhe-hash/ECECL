/*
    Chat2ExcelServer HTTP服务器封装：
        1. 防止头文件重复包含
        2. 包含必要的头文件
        3. 声明服务器配置结构体
        4. 声明Chat2ExcelServer服务器类
        5. 提供服务器启动、停止、运行状态检测接口
*/

// 防止头文件重复包含
#pragma once

// 包含必要的头文件
#include <string>
#include <thread>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <httplib.h>

// 前置声明ChatSDK类，头文件中只使用其指针，完整定义在源文件中引入
namespace ai_chat_sdk {
class ChatSDK;
}

// 服务器配置结构体：集中管理服务器的运行参数
struct ServerConfig {
    std::string ip = "0.0.0.0";                         //  服务器绑定的IP地址，0.0.0.0表示监听本机所有网卡
    int port = 9000;                                    //  服务器监听端口
    int threadCount = 4;                                //  服务器工作线程数
    std::string logPath = "/var/log/chat2ExcelEasy/server.log"; //  服务器日志文件路径
    int logLevel = 2;                                   //  日志级别: 1-debug;2-info;3-warn;4-error;6-off

    // 大模型配置参数（参考ChatServer的实现）
    std::string deepseekAPIKey;                         //  deepseek-chat模型的API密钥（从环境变量deepseek_apikey读取）
    double temperature = 0.7;                           //  温度参数，控制生成文本的随机性
    int maxTokens = 2048;                               //  最大生成令牌数
};

// Chat2ExcelServer服务器类：基于cpp-httplib搭建，负责与前端界面交互
class Chat2ExcelServer {
    public:
        // 构造函数：接受服务器配置，缺省使用默认配置
        //  config: 服务器配置（IP、端口、线程数、日志路径、日志级别）
        Chat2ExcelServer(const ServerConfig &config = ServerConfig());

        // 析构函数：确保服务器线程被正确回收
        ~Chat2ExcelServer();

        // 禁止拷贝与赋值，避免服务器对象被意外复制导致状态混乱
        Chat2ExcelServer(const Chat2ExcelServer &) = delete;
        Chat2ExcelServer &operator=(const Chat2ExcelServer &) = delete;

        // 启动服务器：设置路由规则，并在单独线程中启动HTTP服务器
        //  若服务器已经在运行，则打印提示后直接返回
        void StartServer();

        // 停止服务器：在单独线程中停止HTTP服务器，并等待服务器线程完成
        //  服务器停止后标记运行状态为false，并打印服务器已停止的提示
        void StopServer();

        // 检测服务器是否正在运行
        //  返回值：服务器正在运行返回true，否则返回false
        bool IsRunning() const;

        // 获取服务器配置
        //  返回值：当前服务器的配置信息
        const ServerConfig &GetConfig() const;

        // 获取文件ID到文件路径的映射表（拷贝返回，避免外部修改内部状态）
        //  返回值：文件ID -> 文件路径 的映射
        std::unordered_map<std::string, std::string> GetFileMap() const;
    private:
        // 设置路由规则：将前端界面的请求路由到对应的处理函数（单独方法实现）
        void SetupRoutes();

        // 健康检查路由处理函数：返回服务器运行状态
        //  req: HTTP请求对象
        //  rsp: HTTP响应对象
        void HealthCheckHandler(const httplib::Request &req, httplib::Response &rsp);

        // 上传文件接口处理函数：接收前端上传的文件并保存到本地指定目录
        //  路由：POST /api/UploadFile?filename=xxx，请求体为文件二进制内容
        //  成功返回200 OK，失败返回500 Internal Server Error
        //  req: HTTP请求对象（携带filename查询参数与文件二进制内容）
        //  rsp: HTTP响应对象
        void handleUploadFile(const httplib::Request &req, httplib::Response &rsp);

        // 获取worksheet名称接口处理函数：根据文件ID解析已上传的EXCEL文件，返回所有worksheet名称
        //  路由：GET /api/GetWorksheets?fileID=xxx
        //  成功返回200 OK，失败返回500 Internal Server Error
        //  req: HTTP请求对象（携带fileID查询参数）
        //  rsp: HTTP响应对象
        void handleGetWorksheets(const httplib::Request &req, httplib::Response &rsp);

        // 解析worksheet数据接口处理函数：根据文件ID解析已上传的EXCEL文件，返回指定worksheet的所有数据
        //  路由：GET /api/ParseWorksheet?fileID=xxx&worksheetName=xxx
        //  数据格式：行间用换行符分隔，字段间用逗号分隔，第一行为标题
        //  成功返回200 OK，失败返回500 Internal Server Error
        //  req: HTTP请求对象（携带fileID与worksheetName查询参数）
        //  rsp: HTTP响应对象
        void handleParseWorksheet(const httplib::Request &req, httplib::Response &rsp);

        // 发送消息接口处理函数：接收文件ID与用户消息，解析EXCEL生成提示词，以SSE方式实时推送回复
        //  路由：POST /api/sendMessage，请求体JSON：{"fileId":"xxx","message":"xxx"}
        //  成功返回200 OK + SSE事件流（event: message/data: 内容，最后event: end + data: [DONE]）
        //  失败返回500 Internal Server Error
        //  req: HTTP请求对象
        //  rsp: HTTP响应对象
        //  contentReader: httplib内容读取器，用于分段读取请求体JSON
        void handleSendMessage(const httplib::Request &req, httplib::Response &rsp,
                               const httplib::ContentReader &contentReader);

        // 生成文件ID：以当前时间作为唯一时间戳
        //  返回值：形如20261117103000123的时间戳字符串（精确到毫秒）
        std::string generateFileID() const;

        ServerConfig _config;                 //  服务器配置
        httplib::Server _server;              //  cpp-httplib服务器对象
        std::thread _serverThread;            //  服务器运行线程（与主线程分离，后台运行）
        std::atomic<bool> _running{false};    //  服务器运行状态标记（原子变量，保证线程安全）
        mutable std::mutex _fileMapMutex;     //  保护文件映射表的互斥锁（工作线程池并发访问）
        std::unordered_map<std::string, std::string> _fileIDToPath;  //  文件ID到文件路径的映射
        std::shared_ptr<ai_chat_sdk::ChatSDK> _chatSDK;              //  聊天SDK，负责与大模型交互
};
