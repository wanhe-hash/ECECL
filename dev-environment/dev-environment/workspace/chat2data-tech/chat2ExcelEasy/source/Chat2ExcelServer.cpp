/*
    Chat2ExcelServer HTTP服务器实现：
        1. 包含必要的头文件
        2. 构造/析构函数
        3. 服务器启动：路由设置、独立线程运行、运行状态检测
        4. 服务器停止：独立线程停止、等待服务器线程完成、状态标记
        5. 健康检查路由：返回服务器运行状态
*/

// 包含必要的头文件
#include "Chat2ExcelServer.h"
#include "ExcelParser.h"
#include "PromptTemplate.h"
#include <ai_chat_sdk/ChatSDK.h>
#include <log.h>
#include <util.h>
#include <chrono>
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <json/json.h>

// 上传文件保存目录（按开发文档要求：source/ecxelFiles，不存在则自动创建）
static const std::string kUploadDir = "source/ecxelFiles";

// 本项目使用的聊天模型名称（按开发文档要求只注册deepseek-chat）
static const std::string kChatModelName = "deepseek-chat";

// 构造函数：保存服务器配置，按配置设置HTTP服务器线程池，并初始化ChatSDK
//  config: 服务器配置（IP、端口、线程数、日志路径、日志级别、大模型参数）
Chat2ExcelServer::Chat2ExcelServer(const ServerConfig &config)
    : _config(config)
{
    // 设置服务器工作线程数
    _server.new_task_queue = [this]() {
        return new httplib::ThreadPool(_config.threadCount);
    };

    // 初始化ChatSDK（参考ChatServer中初始化ChatSDK的代码）：创建SDK对象并注册deepseek-chat模型
    _chatSDK = std::make_shared<ai_chat_sdk::ChatSDK>();
    auto deepseekConfig = std::make_shared<ai_chat_sdk::APIConfig>();
    deepseekConfig->_modelName = kChatModelName;        //  模型名称：deepseek-chat
    deepseekConfig->_apiKey = _config.deepseekAPIKey;   //  API密钥（由main函数从环境变量读取）
    deepseekConfig->_temperature = _config.temperature; //  温度参数
    deepseekConfig->_maxTokens = _config.maxTokens;     //  最大生成令牌数
    std::vector<std::shared_ptr<ai_chat_sdk::Config>> modelConfigs = {deepseekConfig};
    if (!_chatSDK->initModels(modelConfigs)) {
        // 初始化失败（如API密钥为空）：记录错误日志，发送消息接口将返回500
        bitelog::g_logger->error("ChatSDK初始化失败, 模型={}, 请检查环境变量deepseek_apikey是否设置", kChatModelName);
    } else {
        bitelog::g_logger->info("ChatSDK初始化成功, 模型={}", kChatModelName);
    }
}

// 析构函数：若服务器仍在运行则先停止，并回收服务器线程
Chat2ExcelServer::~Chat2ExcelServer()
{
    // 服务器正在运行时先停止，防止线程泄漏
    if (_running.load()) {
        StopServer();
    }
    // 等待服务器线程结束，回收线程资源
    if (_serverThread.joinable()) {
        _serverThread.join();
    }
}

// 启动服务器：设置路由规则，并在单独线程中启动HTTP服务器
//  若服务器已经在运行，则打印提示后直接返回
void Chat2ExcelServer::StartServer()
{
    // 检测服务器是否在运行，如果在运行则提示用户后直接返回
    if (_running.load()) {
        INF("服务器已经在运行中，无需重复启动, ip=%s, port=%d", _config.ip.c_str(), _config.port);
        return;
    }

    // 设置路由规则，将前端界面的请求路由到对应的处理函数
    SetupRoutes();

    // 服务器必须在单独线程中运行，与主线程分离，在后台监听端口
    _serverThread = std::thread([this]() {
        // 在指定IP地址和端口上绑定监听套接字
        if (!_server.bind_to_port(_config.ip, _config.port)) {
            // 绑定失败：打印错误日志，标记运行状态为false
            ERR("服务器绑定端口失败, ip={}, port={}", _config.ip, _config.port);
            _running.store(false);
            return;
        }
        // 绑定成功：标记运行状态为true，打印启动成功日志
        _running.store(true);
        INF("服务器启动成功, ip={}, port={}, threads={}", _config.ip, _config.port, _config.threadCount);
        // 进入事件循环，开始监听并处理前端请求
        _server.listen_after_bind();
    });

    // 轮询等待服务器线程完成端口绑定（最多等3秒，避免主线程在绑定完成前误判服务器未运行）
    for (int i = 0; i < 60 && !_running.load(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    if (!_running.load()) {
        ERR("服务器启动失败, ip={}, port={}", _config.ip, _config.port);
    }
}

// 停止服务器：在单独线程中停止HTTP服务器，并等待服务器线程完成
//  服务器停止后标记运行状态为false，并打印服务器已停止的提示
void Chat2ExcelServer::StopServer()
{
    // 若服务器没有运行，则无需停止，直接返回
    if (!_running.load()) {
        INF("服务器未在运行，无需停止");
        return;
    }

    // 该方法必须在单独线程中运行：启动停止线程执行停止动作
    std::thread stopThread([this]() {
        INF("正在停止服务器...");
        // 通知cpp-httplib服务器停止事件循环
        _server.stop();
    });

    // 等待停止线程执行完毕
    stopThread.join();

    // 必须等待服务器线程完成，回收服务器线程资源
    if (_serverThread.joinable()) {
        _serverThread.join();
    }

    // 服务器停止后标记运行状态为false
    _running.store(false);
    // 提示用户服务器已停止
    INF("服务器已停止");
}

// 检测服务器是否正在运行
//  返回值：服务器正在运行返回true，否则返回false
bool Chat2ExcelServer::IsRunning() const
{
    return _running.load();
}

// 获取服务器配置
//  返回值：当前服务器的配置信息
const ServerConfig &Chat2ExcelServer::GetConfig() const
{
    return _config;
}

// 设置路由规则：将前端界面的请求路由到对应的处理函数
void Chat2ExcelServer::SetupRoutes()
{
    // 健康检查路由：GET /healthcheck，返回服务器运行状态
    _server.Get("/healthcheck", [this](const httplib::Request &req, httplib::Response &rsp) {
        HealthCheckHandler(req, rsp);
    });
    INF("路由规则设置完成: GET /healthcheck");

    // 上传文件路由：POST /api/UploadFile，绑定处理函数handleUploadFile
    _server.Post("/api/UploadFile", [this](const httplib::Request &req, httplib::Response &rsp) {
        handleUploadFile(req, rsp);
    });
    INF("路由规则设置完成: POST /api/UploadFile");

    // 获取worksheet名称路由：GET /api/GetWorksheets，绑定处理函数handleGetWorksheets
    _server.Get("/api/GetWorksheets", [this](const httplib::Request &req, httplib::Response &rsp) {
        handleGetWorksheets(req, rsp);
    });
    INF("路由规则设置完成: GET /api/GetWorksheets");

    // 解析worksheet数据路由：GET /api/ParseWorksheet，绑定处理函数handleParseWorksheet
    _server.Get("/api/ParseWorksheet", [this](const httplib::Request &req, httplib::Response &rsp) {
        handleParseWorksheet(req, rsp);
    });
    INF("路由规则设置完成: GET /api/ParseWorksheet");

    // 发送消息路由：POST /api/sendMessage，绑定处理函数handleSendMessage（带content读取器，请求体分段读取）
    _server.Post("/api/sendMessage", [this](const httplib::Request &req, httplib::Response &rsp,
                                            const httplib::ContentReader &contentReader) {
        handleSendMessage(req, rsp, contentReader);
    });
    INF("路由规则设置完成: POST /api/sendMessage");
}

// 健康检查路由处理函数：返回服务器运行状态
//  req: HTTP请求对象
//  rsp: HTTP响应对象
void Chat2ExcelServer::HealthCheckHandler(const httplib::Request &req, httplib::Response &rsp)
{
    (void)req;  // 健康检查不依赖请求内容，显式忽略避免编译警告
    // 响应体：JSON格式的服务器状态
    std::string body = R"({"status":"running"})";
    // 状态码：200 OK；响应头：Content-Type: application/json
    rsp.status = 200;
    rsp.set_content(body, "application/json");
    INF("健康检查请求处理完成, 请求来源: {}:{}", req.remote_addr, req.remote_port);
}

// 生成文件ID：以当前时间作为唯一时间戳（精确到毫秒，形如20261117103000123）
//  返回值：时间戳字符串形式的文件ID
std::string Chat2ExcelServer::generateFileID() const
{
    // 获取当前时间点，拆分为秒级时间与毫秒余数
    auto now = std::chrono::system_clock::now();
    auto nowTime = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    // 格式化秒级时间为年月日时分秒字符串
    std::tm tmStruct;
    localtime_r(&nowTime, &tmStruct);
    char buf[32] = {0};
    std::strftime(buf, sizeof(buf), "%Y%m%d%H%M%S", &tmStruct);
    // 拼接毫秒部分，保证同一秒内的多次上传也能生成唯一文件ID
    return std::string(buf) + std::to_string(ms);
}

// 上传文件接口处理函数：接收前端上传的文件并保存到本地指定目录
//  路由：POST /api/UploadFile?filename=xxx，请求体为文件二进制内容
//  成功返回200 OK，失败返回500 Internal Server Error
//  req: HTTP请求对象（携带filename查询参数与文件二进制内容）
//  rsp: HTTP响应对象
void Chat2ExcelServer::handleUploadFile(const httplib::Request &req, httplib::Response &rsp)
{
    // 1、从查询参数中获取文件名filename
    std::string filename = req.get_param_value("filename");
    if (filename.empty()) {
        // 缺少文件名参数：构建错误响应并返回500
        std::string errorMsg = "上传文件失败, 缺少filename查询参数";
        bitelog::g_logger->error("上传文件失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content(R"({"code":500,"message":"上传文件失败, 缺少filename查询参数"})", "application/json");
        return;
    }

    try {
        // 2、保存excel文件到source/ecxelFiles目录下，目录不存在就创建
        std::error_code ec;
        std::filesystem::create_directories(kUploadDir, ec);
        if (ec) {
            throw std::runtime_error("创建上传目录失败: " + kUploadDir);
        }
        // 拼接文件保存路径，使用bite_scaffold提供的FUTIL文件操作写入二进制内容
        std::string filePath = kUploadDir + "/" + filename;
        if (!biteutil::FUTIL::write(filePath, req.body)) {
            throw std::runtime_error("写入文件失败: " + filePath);
        }

        // 3、创建文件ID到路径映射，文件ID根据当前时间作为唯一时间戳生成
        std::string fileID = generateFileID();
        {
            // 加锁保护映射表，工作线程池会并发调用本接口
            std::lock_guard<std::mutex> lock(_fileMapMutex);
            _fileIDToPath[fileID] = filePath;
        }

        // 4、构建响应结果并返回200 OK
        rsp.status = 200;
        rsp.set_content("{\"code\":200,\"message\":\"上传文件成功\",\"fileID\":\"" + fileID +
                        "\",\"filePath\":\"" + filePath + "\"}", "application/json");
        bitelog::g_logger->info("上传文件成功, 文件名={}, 文件路径={}, 文件ID={}", filename, filePath, fileID);
    } catch (const std::exception &e) {
        // 保存失败：记录错误日志并返回500 Internal Server Error
        std::string errorMsg = e.what();
        bitelog::g_logger->error("上传文件失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content("{\"code\":500,\"message\":\"上传文件失败, " + errorMsg + "\"}", "application/json");
    }
}

// 获取文件ID到文件路径的映射表（拷贝返回，避免外部修改内部状态）
//  返回值：文件ID -> 文件路径 的映射
std::unordered_map<std::string, std::string> Chat2ExcelServer::GetFileMap() const
{
    // 加锁保护映射表后拷贝一份返回
    std::lock_guard<std::mutex> lock(_fileMapMutex);
    return _fileIDToPath;
}

// 获取worksheet名称接口处理函数：根据文件ID解析已上传的EXCEL文件，返回所有worksheet名称
//  路由：GET /api/GetWorksheets?fileID=xxx
//  成功返回200 OK，失败返回500 Internal Server Error
//  req: HTTP请求对象（携带fileID查询参数）
//  rsp: HTTP响应对象
void Chat2ExcelServer::handleGetWorksheets(const httplib::Request &req, httplib::Response &rsp)
{
    // 1、从查询参数中获取文件ID fileID
    std::string fileID = req.get_param_value("fileID");
    if (fileID.empty()) {
        // 缺少文件ID参数：记录错误日志并返回500
        std::string errorMsg = "缺少fileID查询参数";
        bitelog::g_logger->error("获取worksheet名称失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content("{\"code\":500,\"message\":\"获取worksheet名称失败, " + errorMsg + "\"}", "application/json");
        return;
    }

    try {
        // 2、根据fileID从文件ID到路径映射中查找文件路径，不存在则返回500
        std::string filePath;
        {
            // 加锁保护映射表，工作线程池会并发访问
            std::lock_guard<std::mutex> lock(_fileMapMutex);
            auto it = _fileIDToPath.find(fileID);
            if (it == _fileIDToPath.end()) {
                throw std::runtime_error("文件ID不存在: " + fileID);
            }
            filePath = it->second;
        }

        // 3、调用ExcelParser工具类的getWorksheetNames静态方法，获取所有worksheet名称
        std::vector<std::string> worksheetNames = ExcelParser::getWorksheetNames(filePath);

        // 4、构建响应结果并返回200 OK，JSON数组格式如{"code":200,"worksheets":["Sheet1","Sheet2"]}
        std::string worksheetsJson;
        for (size_t i = 0; i < worksheetNames.size(); ++i) {
            if (i > 0) {
                worksheetsJson += ",";
            }
            worksheetsJson += "\"" + worksheetNames[i] + "\"";
        }
        rsp.status = 200;
        rsp.set_content("{\"code\":200,\"worksheets\":[" + worksheetsJson + "]}", "application/json");
        // 拼接worksheet名称列表用于日志输出
        std::string namesStr;
        for (size_t i = 0; i < worksheetNames.size(); ++i) {
            if (i > 0) {
                namesStr += ",";
            }
            namesStr += worksheetNames[i];
        }
        bitelog::g_logger->info("获取worksheet名称成功, 文件ID={}, 文件路径={}, worksheet名称={}", fileID, filePath, namesStr);
    } catch (const std::exception &e) {
        // 解析失败：记录错误日志并返回500 Internal Server Error
        std::string errorMsg = e.what();
        bitelog::g_logger->error("获取worksheet名称失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content("{\"code\":500,\"message\":\"获取worksheet名称失败, " + errorMsg + "\"}", "application/json");
    }
}

// 解析worksheet数据接口处理函数：根据文件ID解析已上传的EXCEL文件，返回指定worksheet的所有数据
//  路由：GET /api/ParseWorksheet?fileID=xxx&worksheetName=xxx
//  数据格式：行间用换行符分隔，字段间用逗号分隔，第一行为标题
//  成功返回200 OK，失败返回500 Internal Server Error
//  req: HTTP请求对象（携带fileID与worksheetName查询参数）
//  rsp: HTTP响应对象
void Chat2ExcelServer::handleParseWorksheet(const httplib::Request &req, httplib::Response &rsp)
{
    // 1、从查询参数中获取文件ID fileID与worksheet名称worksheetName
    std::string fileID = req.get_param_value("fileID");
    std::string worksheetName = req.get_param_value("worksheetName");
    if (fileID.empty() || worksheetName.empty()) {
        // 缺少参数：记录错误日志并返回500
        std::string errorMsg = fileID.empty() ? "缺少fileID查询参数" : "缺少worksheetName查询参数";
        bitelog::g_logger->error("解析worksheet数据失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content("{\"code\":500,\"message\":\"解析worksheet数据失败, " + errorMsg + "\"}", "application/json");
        return;
    }

    try {
        // 2、根据fileID从文件ID到路径映射中查找文件路径，不存在则返回500
        std::string filePath;
        {
            // 加锁保护映射表，工作线程池会并发访问
            std::lock_guard<std::mutex> lock(_fileMapMutex);
            auto it = _fileIDToPath.find(fileID);
            if (it == _fileIDToPath.end()) {
                throw std::runtime_error("文件ID不存在: " + fileID);
            }
            filePath = it->second;
        }

        // 3、调用ExcelParser工具类静态方法，先校验worksheet是否存在，再解析指定worksheet的所有数据
        std::vector<std::string> worksheetNames = ExcelParser::getWorksheetNames(filePath);
        if (std::find(worksheetNames.begin(), worksheetNames.end(), worksheetName) == worksheetNames.end()) {
            // worksheet不存在：按返回案例格式抛出异常，统一走500处理
            throw std::runtime_error("worksheet不存在: " + worksheetName);
        }
        std::string worksheetData = ExcelParser::parseWorksheetData(filePath, worksheetName);

        // 4、构建响应结果并返回200 OK，数据格式：行间换行符分隔，字段间逗号分隔，第一行为标题
        rsp.status = 200;
        rsp.set_content(worksheetData, "text/plain");
        bitelog::g_logger->info("解析worksheet数据成功, 文件ID={}, 文件路径={}, worksheet名称={}", fileID, filePath, worksheetName);
    } catch (const std::exception &e) {
        // 解析失败：记录错误日志并返回500 Internal Server Error
        std::string errorMsg = e.what();
        bitelog::g_logger->error("解析worksheet数据失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content("{\"code\":500,\"message\":\"解析worksheet数据失败, " + errorMsg + "\"}", "application/json");
    }
}

// 构建SSE数据块：按文档格式组装 event + data
//  eventName: 事件名，如message、end
//  data:      data字段内容（message事件为JSON字符串，end事件为[DONE]）
//  返回值：形如"event: message\ndata: {...}\n\n"的SSE数据块
static std::string buildSSEChunk(const std::string &eventName, const std::string &data)
{
    std::string chunk = "event: " + eventName + "\n";
    chunk += "data: " + data + "\n\n";
    return chunk;
}

// 发送消息接口处理函数：接收文件ID与用户消息，解析EXCEL生成提示词，以SSE方式实时推送回复
//  路由：POST /api/sendMessage，请求体JSON：{"fileId":"xxx","message":"xxx"}
//  成功返回200 OK + SSE事件流，失败返回500 Internal Server Error
//  说明：所有可能失败的处理（JSON解析、文件查找、EXCEL解析、提示词生成）都在设置SSE响应头之前完成，
//        失败时才能正确返回500；响应头一旦随分块流发出便无法再修改状态码
//  req: HTTP请求对象
//  rsp: HTTP响应对象
//  contentReader: httplib内容读取器，用于分段读取请求体JSON
void Chat2ExcelServer::handleSendMessage(const httplib::Request &req, httplib::Response &rsp,
                                         const httplib::ContentReader &contentReader)
{
    try {
        // 1、分段读取请求体并解析JSON，获取文件ID fileId与消息message，缺失则返回500
        std::string body;
        contentReader([&body](const char *data, size_t len) {
            body.append(data, len);
            return true;
        });
        Json::Value root;
        Json::CharReaderBuilder readerBuilder;
        std::string jsonErrors;
        std::unique_ptr<Json::CharReader> jsonReader(readerBuilder.newCharReader());
        if (!jsonReader->parse(body.data(), body.data() + body.size(), &root, &jsonErrors) ||
            !root.isMember("fileId") || !root.isMember("message")) {
            throw std::runtime_error("请求体JSON解析失败或缺少fileId/message字段");
        }
        std::string fileId = root["fileId"].asString();
        std::string message = root["message"].asString();
        if (fileId.empty() || message.empty()) {
            throw std::runtime_error("请求体中fileId或message为空");
        }

        // 2、根据fileId从文件ID到路径映射中查找文件路径，不存在则返回500
        std::string filePath;
        {
            // 加锁保护映射表，工作线程池会并发访问
            std::lock_guard<std::mutex> lock(_fileMapMutex);
            auto it = _fileIDToPath.find(fileId);
            if (it == _fileIDToPath.end()) {
                throw std::runtime_error("文件ID不存在: " + fileId);
            }
            filePath = it->second;
        }

        // 3、调用ExcelParser工具类静态方法，解析EXCEL文件所有worksheet的数据
        std::vector<std::string> worksheetNames = ExcelParser::getWorksheetNames(filePath);
        std::string excelData;
        for (const auto &worksheetName : worksheetNames) {
            // 每个worksheet的数据前标注名称，便于大模型区分数据来源
            excelData += "[worksheet: " + worksheetName + "]\n";
            excelData += ExcelParser::parseWorksheetData(filePath, worksheetName);
            excelData += "\n";
        }

        // 4、调用PromptTemplate工具类静态方法，将EXCEL数据与用户消息组装成完整提示词
        std::string fullPrompt = PromptTemplate::buildPrompt(message, excelData);

        // 5、创建会话并通过chatsdk调用大模型（参考ChatServer中发送消息的实现）
        //  为每次请求创建独立会话，流式推送完成后删除，避免会话无限增长
        std::string sessionID = _chatSDK->createSession(kChatModelName);
        if (sessionID.empty()) {
            throw std::runtime_error("创建大模型会话失败, 请检查ChatSDK初始化是否成功");
        }

        // 6、设置SSE响应头（必须在推送任何数据块之前设置）
        //  Content-Type: text/event-stream; Transfer-Encoding: chunked 由set_chunked_content_provider设置
        rsp.set_header("cache-control", "no-cache");
        rsp.set_header("connection", "keep-alive");

        // 7、以SSE格式流式推送：chunked content provider中调用chatsdk流式发送提示词，
        //  通过回调将模型返回的每个增量数据包装成SSE数据块实时推送给前端
        rsp.set_chunked_content_provider("text/event-stream",
            [this, sessionID, fullPrompt, fileId, message](size_t /*offset*/, httplib::DataSink &sink) {
                // 回调：处理模型返回的增量数据chunk，包装成SSE数据块写出
                //  chunk: 模型返回的增量数据
                //  last:  是否为最后一个增量数据
                auto writeChunk = [&](const std::string &chunk, bool last) {
                    // data字段为JSON格式{"content":"..."}，用jsoncpp序列化保证转义正确
                    Json::Value eventJson;
                    eventJson["content"] = chunk;
                    Json::StreamWriterBuilder writerBuilder;
                    writerBuilder["indentation"] = "";
                    std::string dataJson = Json::writeString(writerBuilder, eventJson);
                    // 推送一个message事件数据块
                    std::string sseData = buildSSEChunk("message", dataJson);
                    sink.write(sseData.data(), sseData.size());
                    // 最后一个增量数据：推送end事件与[DONE]标记，并结束流式响应
                    if (last) {
                        std::string endChunk = buildSSEChunk("end", "[DONE]");
                        sink.write(endChunk.data(), endChunk.size());
                        sink.done();    // 表示流式响应结束
                        return false;   // 不再有后续数据
                    }
                    return true;
                };

                // 调用chatsdk流式发送提示词，增量数据通过writeChunk回调推送，返回值为完整回复
                std::string modelReply = _chatSDK->sendMessageStream(sessionID, fullPrompt, writeChunk);

                // 推送完成后删除本次请求的会话，避免会话无限增长
                _chatSDK->deleteSession(sessionID);

                // 按回复是否为空记录成功或失败日志
                if (modelReply.empty()) {
                    // 模型调用失败（如API密钥无效、网络异常）：记录错误日志
                    std::string errorMsg = "模型调用失败, 请检查deepseek_apikey是否有效";
                    bitelog::g_logger->error("发送消息失败, 错误信息={}", errorMsg);
                } else {
                    // 按文档要求记录成功日志
                    bitelog::g_logger->info("发送消息成功, 文件ID={}, 消息={}, 回复长度={}", fileId, message, modelReply.size());
                }
                // 无论成功失败都正确结束流式响应
                sink.done();
                return false;   // 不再有后续数据
            });
    } catch (const std::exception &e) {
        // 全流程异常：记录错误日志并返回500 Internal Server Error（此时尚未发送SSE响应头，可正常设置状态码）
        std::string errorMsg = e.what();
        bitelog::g_logger->error("发送消息失败, 错误信息={}", errorMsg);
        rsp.status = 500;
        rsp.set_content("{\"code\":500,\"message\":\"发送消息失败, " + errorMsg + "\"}", "application/json");
    }
}
