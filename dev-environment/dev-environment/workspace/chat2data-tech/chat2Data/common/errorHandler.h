/*
    errorHandler 错误处理模块：
        1. 防止头文件重复包含
        2. 包含必要的头文件
        3. 定义错误码枚举类ErrorCode
        4. 声明全局方法error2String：将错误码转换为错误描述符
        5. 声明全局方法getServiceName：将错误码转换为所属子服务名称
        6. 声明Chat2DataException异常类：处理chat2Data项目中发生的异常情况
*/

// 防止头文件重复包含
#pragma once

// 包含必要的头文件
#include <exception>
#include <string>

/*
    命名空间chat2Data：存放chat2Data项目公共模块代码（错误码、异常等），
    将项目自有类型与全局方法隔离在命名空间内，避免与第三方库命名冲突
*/
namespace chat2Data {

/*
    错误码枚举类ErrorCode：使用C++11标准定义，枚举值为整数类型
    包含通用成功码SUCCESS以及各子服务的错误码，每个子服务的错误码范围注释如下：
*/
enum class ErrorCode : int {
    SUCCESS = 0,    // 通用成功码

    // 用户子服务错误码范围：100~199，错误码格式：USER_xxx_xxx，如：USER_NICKNAME_EXISTS 用户昵称已存在
    USER_PASSWORD_ENCRYPT_ERROR = 100,     //  密码加密失败
    USER_PASSWORD_INVALID,                 //  密码无效
    USER_SESSION_CREATE_ERROR,             //  会话创建失败
    USER_SESSION_CACHE_ERROR,              //  会话缓存保存失败
    USER_SESSION_DELETE_ERROR,             //  会话删除失败
    USER_SESSION_INVALID,                  //  会话无效或已过期
    USER_SAVE_VERIFY_CODE_FAILED,          //  保存验证码失败
    USER_VERIFY_CODE_EXPIRED,              //  验证码已过期
    USER_VERIFY_CODE_ERROR,                //  验证码错误
    USER_LOGIN_FAILED,                     //  登录失败
    USER_SESSION_LOGIN_FAILED,             //  会话登录失败
    USER_EMAIL_LOGIN_PARAM_ERROR,          //  邮箱登录参数错误
    USER_LOGOUT_FAILED,                    //  退出登录失败
    USER_SAVE_USER_INFO_FAILED,            //  保存用户信息失败
    USER_NOT_FOUND,                        //  用户不存在
    USER_NICKNAME_EMPTY,                   //  昵称不能为空
    USER_NICKNAME_EXIST,                   //  昵称已存在
    USER_EMAIL_EMPTY,                      //  邮箱不能为空
    USER_EMAIL_EXIST,                      //  邮箱已存在
    USER_REGISTER_PARAM_ERROR,             //  注册参数错误
    USER_GET_USER_INFO_PARAM_ERROR,        //  获取用户信息参数错误

    // 文件子服务错误码范围：200~299，错误码格式：FILE_xxx_xxx，如：FILE_NOT_FOUND 文件不存在
    FILE_PARAM_INVALID = 200,              //  参数无效
    FILE_NOT_FOUND,                        //  文件不存在
    FILE_UPLOAD_FASTDFS_FAILED,            //  文件上传FastDFS失败
    FILE_SAVE_LOCAL_FAILED,                //  文件保存本地失败
    FILE_DELETE_FAILED,                    //  文件删除失败
    FILE_INFO_SAVE_FAILED,                 //  文件信息保存失败
    FILE_EXCEL_PARSE_FAILED,               //  Excel文件解析失败
    FILE_SQLITE_UPLOAD_FAILED,             //  SQLite文件上传失败
    FILE_PERMISSION_DENIED,                //  文件权限被拒绝
    FILE_WORKSHEET_SAVE_FAILED,            //  Worksheet信息保存失败
    FILE_UPLOAD_EXCEED_MAX_SIZE,           //  文件大小超过限制
    FILE_SESSION_INVALID,                  //  会话无效或已过期
    FILE_FILEID_EMPTY,                     //  文件ID为空
    FILE_SQLITE_FILE_NOT_FOUND,            //  SQLite文件不存在
    FILE_EXCEL_WORKSHEETS_GET_FAILED,      //  获取Excel工作表列表失败
    FILE_STORAGE_SERVICE_FAILED,           //  存储子服务调用失败

    // 数据库子服务错误码范围：300~399，错误码格式：DB_xxx_xxx，如：DB_CONNECTION_FAILED 数据库连接失败
    DB_PARAM_INVALID = 300,                //  参数无效
    DB_CONNECTION_FAILED,                  //  数据库连接失败
    DB_CONNECTION_NOT_EXISTS,              //  数据库连接不存在
    DB_CONNECTION_INVALID,                 //  数据库连接无效
    DB_SQL_EXECUTE_FAILED,                 //  SQL语句执行失败
    DB_TABLE_NOT_FOUND,                    //  表不存在
    DB_TEMP_TABLE_CREATE_FAILED,           //  临时表创建失败
    DB_BACKUP_TABLE_FAILED,                //  备份表失败
    DB_SQLITE_DOWNLOAD_FAILED,             //  SQLite文件下载失败
    DB_TEMP_TABLE_NOT_FOUND,               //  临时表不存在
    DB_TEMP_TABLE_DELETE_FAILED,           //  临时表删除失败
    DB_SAMPLE_DATA_GET_FAILED,             //  获取采样数据失败
    DB_TABLE_DATA_GET_FAILED,              //  获取表数据失败
    DB_TABLE_STRUCT_GET_FAILED,            //  获取表结构失败
    DB_IMPORT_DATA_FAILED,                 //  导入数据失败
    DB_DROP_TABLE_FAILED,                  //  删除表失败
    DB_USER_ALL_CONN_DELETE_FAILED,        //  删除用户所有连接失败

    // Excel解析子服务错误码范围：400~499，错误码格式：EXCEL_xxx_xxx，如：EXCEL_PARSE_FAILED Excel解析失败
    EXCEL_FILE_PATH_INVALID = 400,         //  文件路径无效
    EXCEL_FILE_OPEN_FAILED,                //  文件打开失败
    EXCEL_WORKSHEET_NOT_FOUND,             //  工作表不存在
    EXCEL_PARSE_FAILED,                    //  Excel解析失败
    EXCEL_DATA_INVALID,                    //  Excel数据无效

    // 通知子服务错误码范围：500~599，错误码格式：NOTIFY_xxx_xxx，如：NOTIFY_SEND_FAILED 通知发送失败
    NOTIFY_PARAM_EMPTY = 500,              //  参数不能为空
    NOTIFY_SEND_FAILED,                    //  邮件发送失败
    NOTIFY_EMAIL_INVALID,                  //  邮箱地址无效
    NOTIFY_CODE_INVALID,                   //  验证码无效
    NOTIFY_SUBJECT_INVALID,                //  邮件主题无效

    // AI子服务错误码范围：600~699，错误码格式：AI_xxx_xxx，如：AI_MODEL_NOT_FOUND AI模型不存在
    AI_PARAM_INVALID = 600,                //  参数无效
    AI_SESSION_CREATE_ERROR,               //  会话创建失败
    AI_SESSION_SAVE_ERROR,                 //  会话保存失败
    AI_SESSION_NOT_FOUND,                  //  会话不存在
    AI_SESSION_PERMISSION_DENIED,          //  会话权限被拒绝
    AI_GET_MODELS_FAILED,                  //  获取模型列表失败
    AI_SEND_MESSAGE_FAILED,                //  发送消息失败
    AI_SEND_MESSAGE_NOT_IMPLEMENTED,       //  发送消息功能未实现
    AI_MODEL_NOT_AVAILABLE,                //  模型不可用
    AI_UPDATE_SESSION_FILE_FAILED,         //  更新Excel文件和聊天会话关联失败
    AI_CHATSESSION_NOT_OWNED_BY_USER,      //  聊天会话不属于当前用户

    // 网关子服务错误码范围：700~799，错误码格式：GATEWAY_xxx_xxx，如：GATEWAY_CONNECTION_FAILED 网关连接失败
};

/**
 * 将错误码转换为错误描述符
 *   code: 错误码，ErrorCode枚举类中的值
 *   返回值：std::string，错误码对应的错误描述符；错误码不存在时返回"未知错误"
 */
std::string error2String(ErrorCode code);

/**
 * 获取错误码所属的子服务名称
 *   code: 错误码，ErrorCode枚举类中的值
 *   返回值：std::string，错误码所属的子服务名称（gatewayService/userService/fileService/
 *           dbService/excelService/notifyService/aiService）；错误码为SUCCESS时返回"成功"；
 *           错误码不属于任何子服务范围时返回"未知服务"
 */
std::string getServiceName(ErrorCode code);

/*
    Chat2DataException异常类：继承自std::exception，用于处理chat2Data项目中发生的异常情况
*/
class Chat2DataException : public std::exception {
    public:
        /**
         * 构造函数：接收一个错误码，并根据错误码组装异常信息
         *   errorCode: 错误码，ErrorCode枚举类中的值
         */
        explicit Chat2DataException(ErrorCode errorCode);

        /**
         * 获取异常信息（重写std::exception::what）
         *   返回值：const char*，格式为："[服务名称]: 错误描述符"
         */
        const char* what() const noexcept override;

        /**
         * 获取错误码
         *   返回值：ErrorCode，异常携带的错误码，即构造时传入的错误码
         */
        ErrorCode getErrorCode() const noexcept;

    private:
        ErrorCode m_errorCode;      //  错误码：ErrorCode枚举类中的值
        std::string m_message;      //  错误描述符：error2String方法返回的错误描述符字符串（组装服务名称前缀后的异常信息）
};

}  // namespace chat2Data
