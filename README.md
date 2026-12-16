# ECECL

**用自然语言操作 Excel 与数据库的 C++ 微服务项目合集** —— 包含 `chat2Data`（7 服务微服务架构）与 `chat2ExcelEasy`（单体 + Vue3 前端）两套系统，以及配套的 Docker 中间件编排与第三方依赖库。

用户上传 Excel 表格或连接数据库后，用中文提问，系统调用大模型生成 SQL / 分析结论并以图表形式返回。

---

## 目录

- [目录结构](#目录结构)
- [两套系统](#两套系统)
- [技术栈](#技术栈)
- [服务与端口清单](#服务与端口清单)
- [数据库表](#数据库表)
- [网关 API 路由](#网关-api-路由)
- [快速开始](#快速开始)
- [配置与密钥](#配置与密钥)
- [编译源码](#编译源码)
- [已知问题与注意事项](#已知问题与注意事项)
- [第三方依赖](#第三方依赖)
- [许可证](#许可证)

---

## 目录结构

```text
ECECL/
├── README.md
├── .gitignore
│
├── dev-environment/                      # 中间件编排（docker compose）
│   ├── docker-compose.yml                # 9 个中间件/开发环境服务
│   ├── .env.example                      # MySQL/RabbitMQ/ES 密码
│   ├── dockerfile                        # 开发环境镜像构建脚本
│   ├── mysql/                            # my.cnf + sql.d/ 初始化脚本
│   ├── redis/redis.conf
│   ├── rabbitmq/
│   ├── elasticsearch/                    # 配置 + analysis-ik 分词插件
│   ├── kibana/kibana.yml
│   ├── fastdfs/client.conf
│   └── dev-environment/
│       └── workspace/                    # 挂载到容器 /home/dev/workspace
│           ├── chat2data-tech/           # ★ 业务源码
│           │   ├── chat2Data/            # 7 个 C++ 微服务
│           │   └── chat2ExcelEasy/       # 单体服务 + Vue3 前端
│           └── libSource/                # 第三方依赖库源码
│               ├── OpenXLSX/
│               ├── AIModelAcessTech/
│               └── cpp-microservice-scaffold/
│
└── chat2data-image/                      # 业务服务编排（docker compose）
    ├── docker-compose.yml                # 7 个业务服务
    ├── .env.example                      # 项目名 + 大模型 API Key
    └── sql/                              # 建库建表脚本（6 个）
```

> `workspace/` 保持与宿主机一致的嵌套路径，是因为 `dev-environment/docker-compose.yml` 里
> bind mount 写的是 `./dev-environment/workspace:/home/dev/workspace`。克隆后目录结构不变，
> `docker compose up` 可直接工作。

**未纳入版本库的内容**（见 `.gitignore`）：`build/` 构建产物、`node_modules/`、`dist/`、
日志、SQLite 运行时库文件 `*.db`、`.env` 密钥文件、IDE 配置。

---

## 两套系统

### 1. chat2Data —— 微服务架构

单镜像多二进制：7 个服务共用同一套代码与配置模板，启动时由 `entrypoint.sh` 用 `envsubst`
把 `chat2DataT.conf` 渲染成 `chat2Data.conf`，再 `exec ${BIN_NAME}`。

```text
                        ┌──────────────────────────┐
   浏览器  ──HTTP:8000──▶│  GatewayService (8000)   │  挂载静态前端 www/
                        │  httplib 路由 + brpc 转发  │
                        └────────────┬─────────────┘
                                     │ brpc（服务名寻址）
        ┌────────────┬───────────────┼───────────────┬──────────────┬───────────────┐
        ▼            ▼               ▼               ▼              ▼               ▼
   UserService  NotifyService  ExcelParserService  FileService   dbService      AIService
     (8001)       (8002)          (8003)           (8004)        (8005)          (8006)
   注册/登录/    邮件验证码      Excel 解析        上传/下载/     数据库连接      大模型问答
   会话管理      异步发送        工作表入库        预览          表数据查询      流式输出
        │            │               │               │              │               │
        └────────────┴───────────────┴───────┬───────┴──────────────┴───────────────┘
                                             ▼
              etcd（服务注册/发现）· MySQL（业务数据）· Redis（会话/缓存）· FastDFS（文件）
```

- 服务注册：每个子服务启动后向 etcd 注册，key 形如 `/UserService/<uuid>`，value 形如 `user:8001`；
  Gateway 侧按服务名取 channel 后转发。
- 配置驱动：`chat2Data.conf` 统一声明 etcd / MySQL / Redis / FastDFS / 邮箱 / AI 参数，
  端口与服务名由 compose 环境变量 `LISTEN_PORT`、`SVC_SERVICE_NAME`、`SVC_SERVICE_ADDR` 注入。

### 2. chat2ExcelEasy —— 单体 + 前端

```text
   浏览器 ──▶ Vue3 + Vite + Element Plus (web/)
                    │  HTTP
                    ▼
        Chat2ExcelServer (0.0.0.0:9000, 4 线程)
          ├─ ExcelParser      解析上传的 xlsx（OpenXLSX）
          ├─ PromptTemplate   组装提示词
          ├─ ai_chat_sdk      调用 DeepSeek，会话存 SQLite
          └─ /healthcheck     健康检查
```

- API Key 从环境变量 `deepseek_apikey` 读取，未设置时发送消息接口不可用。
- 日志优先写 `/var/log/chat2ExcelEasy/server.log`，不可写时回退到 `./log/server.log`。

---

## 技术栈

| 层面 | 选型 |
| --- | --- |
| 语言 / 标准 | C++17；CMake ≥ 3.10（chat2Data）/ ≥ 3.15（chat2ExcelEasy） |
| RPC 框架 | brpc |
| 服务注册发现 | etcd（etcd-cpp-api） |
| 序列化 | Protobuf（6 个 `.proto`，代码生成到 `proto/protoCode/`） |
| ORM | ODB（生成代码在 `data/odb/`，建表 SQL 在 `data/sql/`） |
| HTTP | cpp-httplib（Gateway / chat2ExcelEasy） |
| 数据库 | MySQL 8.0、SQLite（本地会话） |
| 缓存 | Redis 7.4（redis++ / hiredis） |
| 文件存储 | FastDFS（tracker + storage） |
| 日志 | spdlog |
| 其他库 | jsoncpp、gflags、fmt、cpprest、leveldb、OpenSSL |
| 消息队列 | RabbitMQ（中间件已编排，业务代码未直接使用） |
| 检索 | Elasticsearch + analysis-ik、Kibana（中间件已编排） |
| 前端 | Vue 3.5 + Vite 5 + TypeScript + Element Plus |
| 大模型 | DeepSeek / ChatGPT / Gemini（chat2Data）、DeepSeek（chat2ExcelEasy） |
| Excel | OpenXLSX |
| 容器 | Docker + Docker Compose v2 |

---

## 服务与端口清单

### 中间件（`dev-environment/docker-compose.yml`）

| 服务 | 容器名 | 宿主机端口 → 容器端口 | 说明 |
| --- | --- | --- | --- |
| dev-environment | dev-env-service | 2222 → 22，9000–9009 | 开发环境（gcc/g++/cmake/git），SSH 可连 |
| dev-mysql | mysql-service | 3308 → 3306 | 业务库 `chat2Data` |
| dev-redis | redis-service | 6380 → 6379 | `requirepass` 认证 |
| dev-etcd | etcd-service | 2379，2380 | 服务注册中心 |
| dev-rabbitmq | rabbitmq-service | 5672，15672 | 账号 `admin` |
| dev-elasticsearch | elasticsearch-service | 9200，9300 | 预装 analysis-ik 插件 |
| dev-kibana | kibana-service | 5601 | 依赖 ES 健康后启动 |
| dev-tracker | fdfs-tracker-service | 22122 | FastDFS tracker |
| dev-storage | fdfs-storage-service | 23000 | FastDFS storage |

网络：`dev-environment_dev-network`（bridge）。

> 容器之间互访用**服务名 + 容器端口**（如 `dev-mysql:3306`），宿主机访问用**映射端口**（如 `127.0.0.1:3308`）。

### 业务服务（`chat2data-image/docker-compose.yml`）

| 服务 | 容器名 | 二进制 | 端口 |
| --- | --- | --- | --- |
| gateway | gateway-service | GatewayService | 8000 |
| user | user-service | UserService | 8001 |
| notify | notify-service | NotifyService | 8002 |
| excel | excel-service | ExcelParserService | 8003 |
| file | file-service | FileService | 8004 |
| database | database-service | dbService | 8005 |
| ai | ai-service | AIService | 8006 |

业务 compose 使用 `external: true` 引用中间件网络，因此**必须先启动 `dev-environment`**。

---

## 数据库表

`chat2Data` 库共 5 张表，初始化脚本按文件名顺序执行（`mysql/sql.d/` 与 `chat2data-image/sql/` 内容一致）：

| 序号 | 脚本 | 表 | 用途 |
| --- | --- | --- | --- |
| 1 | `1. createdb.sql` | — | 创建 `chat2Data` 库 |
| 2 | `2. userEntity.sql` | `tbl_user` | 用户：昵称、邮箱、密码 |
| 3 | `3. sessionEntity.sql` | `tbl_session` | 登录会话 |
| 4 | `4. fileInfoEntity.sql` | `tbl_fileInfo` | 上传文件元信息 |
| 5 | `5. worksheetEntity.sql` | `tbl_worksheet` | Excel 工作表解析结果 |
| 6 | `6. chatSessionEntity.sql` | `tbl_chatSession` | AI 会话记录 |

> `docker-entrypoint-initdb.d` 只在数据目录为空时执行。MySQL 当前使用匿名卷，
> `docker compose down -v` 会清空数据库。

---

## 网关 API 路由

全部由 `GatewayService`（8000）对外暴露，内部转 brpc 调用。

**用户**

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| POST | `/api/user/valid/nickname` | 昵称查重 |
| POST | `/api/user/valid/email` | 邮箱查重 |
| POST | `/api/user/register` | 注册 |
| POST | `/api/user/passwd/login` | 密码登录 |
| POST | `/api/user/code` | 获取邮箱验证码 |
| POST | `/api/user/vcode/login` | 验证码登录 |
| POST | `/api/user/session/login` | 会话登录 |
| POST | `/api/user/logout` | 登出 |
| GET | `/api/user/info` | 当前用户信息 |

**文件**

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| POST | `/api/file/upload/info` | 上传前登记文件信息 |
| POST | `/api/file/upload` | 上传文件 |
| POST | `/api/file/sqlite/upload` | 上传 SQLite 文件 |
| GET | `/api/file/info` | 文件详情 |
| GET | `/api/file/download` | 下载 |
| POST | `/api/file/preview` | 预览 |
| POST | `/api/file/list` | 文件列表 |
| POST | `/api/file/chat/map` | 文件与会话映射 |
| DELETE | `/api/file/{id}` | 删除文件 |

**数据库**

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| POST | `/api/db/connect` | 建立连接 |
| POST | `/api/db/disconnect` | 断开连接 |
| POST | `/api/db/connection/status` | 连接状态 |
| GET | `/api/db/tables` | 表清单 |
| POST | `/api/db/table/data` | 表数据 |

**AI**

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| POST | `/api/ai/models` | 可用模型列表 |
| POST | `/api/ai/session/create` | 新建会话 |
| POST | `/api/ai/chatSessionLists` | 会话列表 |
| POST | `/api/ai/history` | 历史消息 |
| POST | `/api/ai/sendStreamMessage` | 发送消息（流式） |
| POST | `/api/ai/delete` | 删除会话 |

---

## 快速开始

### 前置条件

- Linux（x86_64），Docker Engine + Docker Compose v2
- 宿主机在 `docker` 用户组内
- 镜像均来自阿里云私有仓库 `crpi-l2mxiaa0yapq1c5e.cn-chengdu.personal.cr.aliyuncs.com`，需能访问

### 1. 启动中间件

```bash
cd dev-environment
cp .env.example .env        # 填入密码
docker compose up -d
docker compose ps           # 等待 mysql / redis / elasticsearch 变为 healthy
```

### 2. 启动业务服务

```bash
cd chat2data-image
cp .env.example .env        # 填入 COMPOSE_PROJECT_NAME 与三个 API Key
docker compose up -d
docker compose ps           # 7 个服务应全部 healthy
```

### 3. 访问

- 前端：`http://<宿主机IP>:8000`
- Kibana：`http://<宿主机IP>:5601`
- RabbitMQ 控制台：`http://<宿主机IP>:15672`

> 前端静态资源（`www/`）打包在业务镜像内，不在本仓库源码中。
> 其中的 `js/config.js` 的 `API_BASE_URL` 需改成实际宿主机地址与 8000 端口，
> 例如 `http://192.168.72.134:8000`。该文件在容器内，容器重建后会还原。

### 4. chat2ExcelEasy（可选）

```bash
cd dev-environment/dev-environment/workspace/chat2data-tech/chat2ExcelEasy

# 后端：编译（依赖同级的 ../../libSource/OpenXLSX 与 GTest）
cmake -S . -B build
cmake --build build -j$(nproc)

# 运行前注入 API Key
export deepseek_apikey=sk-xxxxxxxx
./build/chat2_excel_server     # 监听 0.0.0.0:9000

# 单元测试（可选）
cd build && ctest

# 前端
cd ../web
npm install
npm run dev                   # 开发模式
npm run build                 # 产物在 web/dist/
```

---

## 配置与密钥

**本仓库中所有凭据均已替换为占位符，开箱不可直接运行，需按下表填写。**

| 位置 | 字段 | 填写内容 |
| --- | --- | --- |
| `dev-environment/.env` | `MYSQL_ROOT_PASSWORD` | MySQL root 密码 |
| `dev-environment/.env` | `RABBITMQ_DEFAULT_PASS` | RabbitMQ `admin` 密码 |
| `dev-environment/.env` | `ELASTIC_PASSWORD` | Elasticsearch 密码 |
| `dev-environment/redis/redis.conf` | `requirepass` | Redis 密码 |
| `dev-environment/kibana/kibana.yml` | `elasticsearch.password` | 同 `ELASTIC_PASSWORD` |
| `chat2data-image/.env` | `DEEPSEEK_API_KEY` | DeepSeek API Key |
| `chat2data-image/.env` | `CHATGPT_API_KEY` | OpenAI API Key |
| `chat2data-image/.env` | `GEMINI_API_KEY` | Gemini API Key |
| `chat2Data/chat2Data.conf` | `--mysql_passwd` | 同 `MYSQL_ROOT_PASSWORD` |
| `chat2Data/chat2Data.conf` | `--redis_passwd` | 同 `requirepass` |
| `chat2Data/chat2Data.conf` | `--mail_username` / `--mail_from` | 发信邮箱账号 |
| `chat2Data/chat2Data.conf` | `--mail_password` | 邮箱 SMTP 授权码 |

注意：

- `.env` 已被 `.gitignore` 忽略，**不要**把真实密钥写进 `docker-compose.yml` 或 `chat2Data.conf`。
- `redis.conf`、`kibana.yml`、`chat2Data.conf` 不是 compose 模板，不支持 `${VAR}`，只能手改。
- 单元测试代码（`chat2Data/test/**`）中的密码常量仍是课程默认值 `123456`。
  若你修改了 `.env` / `redis.conf` 中的密码，需同步修改这些测试常量，否则测试会连接失败。
- `chat2Data/test/svc_notifyService/main.cc` 是邮件发送示例，账号与授权码同样需要自行填写。
- 若历史上提交过真实密钥，仅删掉提交不够，需**吊销并重新生成**对应 API Key。

---

## 编译源码

推荐在 `dev-env-service` 容器内编译（已预装 gcc 11.4 / g++ 11.4 / make 4.3 / cmake 3.22 / git 2.34）。

```bash
# 宿主机进入容器（-u dev 以 uid 1000 身份，避免产物属主为 root）
docker exec -it -u dev dev-env-service /bin/bash
cd ~/workspace/chat2data-tech/chat2Data

cmake -S . -B build
cmake --build build -j$(nproc)
# 产物：build/bin/{GatewayService,UserService,NotifyService,
#                 ExcelParserService,FileService,dbService,AIService}
```

依赖库（brpc、protobuf、spdlog、redis++、etcd-cpp-api、cpprest 等）与 `bite_scaffold`
均由开发环境镜像预装，CMake 通过 `COMMON_LIBRARIES` 统一链接。

---

## 已知问题与注意事项

1. **`chat2Data.conf` 中 MySQL 主机名疑似拼写错误**：`--mysql_host=dev-msyql`，而 compose
   服务名为 `dev-mysql`。若数据库连接失败，优先检查此处。
2. **服务名与容器名不一致**：配置里用 `dev-etcd` / `dev-redis` / `dev-tracker`（compose 服务名），
   实际容器名为 `etcd-service` / `redis-service` / `fdfs-tracker-service`。自定义 bridge 网络上
   两者都能解析，但不要混用。
3. **中间件重建后业务服务不会自动重新注册**：etcd 客户端掉线后不重连，表现为网关返回 503
   （`Failed to get UserService channel`）。需重启业务容器：
   ```bash
   docker compose -f chat2data-image/docker-compose.yml restart
   ```
4. **MySQL 使用匿名卷**：`docker compose down -v` 会丢失全部业务数据，生产环境应改为具名卷。
5. **容器名硬编码**：`chat2data-image/docker-compose.yml` 的 `container_name` 是固定的，
   跨 compose 项目会冲突，务必保留 `.env` 中的 `COMPOSE_PROJECT_NAME=chat2data`。
6. **端口暴露过宽**：8001–8006、3308、6380、2379 等全部映射到宿主机，且默认密码简单。
   仅本机调试可接受，对外发布前应收敛端口并更换强密码。
7. **容器内运行时改动不持久**：如前端 `config.js`、容器 `/etc/hosts` 中的域名映射，
   容器重建即失效。建议改用 compose 网络 `aliases` 或 volume 挂载。

---

## 第三方依赖

`libSource/` 下的源码随仓库一同提供：

| 库 | 路径 | 说明 | 许可 |
| --- | --- | --- | --- |
| OpenXLSX | `libSource/OpenXLSX` | xlsx 读写 | BSD 3-Clause |
| AIModelAcessTech | `libSource/AIModelAcessTech` | 大模型接入 SDK（`sdk/`）与示例服务端（`ChatServer/`） | 见仓库 |
| cpp-microservice-scaffold | `libSource/cpp-microservice-scaffold` | C++ 微服务脚手架 `bite_scaffold` | 见仓库 |

`dev-environment/dockerfile` 展示了如何在开发环境镜像之上追加依赖
（`libavformat-dev`、`libavcodec-dev`、`sqlite3`、`libsqlite3-dev`、`libpugixml-dev`、`clangd`）。

---

## 许可证

`chat2data-tech/` 目录下的源码以 **MIT License** 发布，详见
[`chat2data-tech/LICENSE`](dev-environment/dev-environment/workspace/chat2data-tech/LICENSE)。

各第三方库保留其原有许可证。
