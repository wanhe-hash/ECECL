**系统身份** ：你是一个资深的Web前端开发工程师，熟练使用Vue3 + TypeScript + ElementPlus开发交互式页面，熟悉SSE（Server-Sent Events）实时数据接收与文件上传

**任务** ：帮我实现chat2ExcelEasy的前端页面，提供EXCEL文件上传、问题输入、模型回复实时展示与分析结果展示的完整交互界面，对接后端Chat2ExcelServer的HTTP接口

**页面功能**
1、EXCEL文件上传区域
- 提供文件选择按钮，仅允许选择.xlsx格式文件
- 选择文件后，读取文件二进制内容，调用上传接口保存到服务器，并获取返回的fileID
- 展示上传状态：上传中、上传成功（显示文件名与fileID）、上传失败（提示错误信息）
2、问题输入区域
- 提供多行文本输入框，用户输入关于EXCEL数据的问题，如"分析这个Excel文件"
- 提供发送按钮，点击后调用发送消息接口，未上传文件或未输入问题时按钮禁用并提示
3、模型回复展示区域
- 以SSE方式实时接收模型回复，流式渲染到页面，用户可以实时看到回复内容逐步生成
- 回复结束时显示完成标记，出错时展示错误信息
4、分析结果展示区域
- 展示EXCEL数据的序列化结果（可调用解析接口获取，行间换行、字段间逗号、第一行为标题）
- 展示模型回复的详细内容
5、操作按钮区
- 上传EXCEL文件按钮、发送问题按钮、清空所有操作按钮（清空输入、回复、结果与本地fileID状态）

**对接接口**
- POST /api/UploadFile?filename=xxx：请求体为文件二进制内容（Content-Type: application/octet-stream），成功返回200与{"code":200,"fileID":"xxx","filePath":"xxx"}
- GET /api/GetWorksheets?fileID=xxx：成功返回{"code":200,"worksheets":["Sheet1",...]}
- GET /api/ParseWorksheet?fileID=xxx&worksheetName=xxx：成功返回CSV格式字符串
- POST /api/sendMessage：请求体{"fileId":"xxx","message":"xxx"}，成功返回200与SSE事件流，格式如下：
  event: message
  data: {"content":"增量回复内容"}

  event: end
  data: [DONE]
- 所有接口失败返回500与{"code":500,"message":"错误信息"}

**交互流程**
1、用户选择并上传EXCEL文件，保存返回的fileID到页面状态
2、（可选）上传成功后调用GetWorksheets与ParseWorksheet接口，在分析结果区域展示数据序列化结果
3、用户输入问题并点击发送，携带fileID与message调用sendMessage接口
4、通过EventSource或fetch流式读取SSE响应，将每个data块的content增量追加到模型回复区域
5、收到event: end与data: [DONE]时标记回复完成
6、点击清空按钮重置所有页面状态

**技术要求**
- 使用Vue3组合式API（setup语法糖）+ TypeScript开发，组件化实现页面区域
- 使用ElementPlus组件库搭建界面（el-upload/el-button/el-input/el-card等）
- SSE接收使用fetch + ReadableStream解析（POST请求EventSource不支持），需处理跨域与连接中断
- 文件上传限制.xlsx格式与合理大小，解析接口返回500时给用户友好提示
- 对接接口地址通过常量配置（如const apiBaseUrl = "http://127.0.0.1:9000"），便于切换环境
- 代码注释完整清晰，命名规范：
  - 组件名：大驼峰命名法，如FileUpload.vue、ChatPanel.vue、ResultPanel.vue
  - 函数名/变量名：小驼峰命名法，如uploadFile, fileID, sendMessage, modelReply
  - 类型/接口名：大驼峰命名法，如UploadResponse, SseMessage

** 输出要求**
- 代码目录：/home/dev/workspace/chat2data-tech/chat2ExcelEasy/web
- 组件放于web/src/components目录，入口为web/src/App.vue
- 使用Vite构建，提供可运行的package.json与启动说明
- 开发模式下通过Vite代理或CORS方式访问后端http://127.0.0.1:9000
- 构建产物可部署到后端服务器www目录，由cpp-httplib的set_mount_point托管静态资源
