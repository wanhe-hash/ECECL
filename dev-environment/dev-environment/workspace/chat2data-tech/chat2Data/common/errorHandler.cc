/*
    errorHandler 错误处理模块实现：
        1. 包含必要的头文件
        2. 实现全局方法error2String：采用unordered_map建立错误码和描述符映射
        3. 实现全局方法getServiceName：根据错误码取值范围返回所属子服务名称
        4. 实现Chat2DataException异常类：构造时根据错误码组装异常信息，what()返回异常信息
*/

// 包含必要的头文件：项目头文件
#include "errorHandler.h"

// 包含必要的头文件：标准库
#include <string>
#include <unordered_map>

// 命名空间chat2Data：与头文件保持一致，公共模块实现均位于该命名空间内
namespace chat2Data {

/**
 * 将错误码转换为错误描述符
 *   code: 错误码，ErrorCode枚举类中的值
 *   返回值：std::string，错误码对应的错误描述符；错误码不存在时返回"未知错误"
 */
std::string error2String(ErrorCode code)
{
    // 采用unordered_map建立错误码和错误描述符的映射关系
    static const std::unordered_map<ErrorCode, std::string> errorCodeMap = {
        // ===== 通用错误码描述符 =====
        {ErrorCode::SUCCESS, "操作成功"},

        // ===== 用户子服务错误码描述符 =====
        {ErrorCode::USER_PASSWORD_ENCRYPT_ERROR, "密码加密失败"},
        {ErrorCode::USER_PASSWORD_INVALID, "密码无效"},
        {ErrorCode::USER_SESSION_CREATE_ERROR, "会话创建失败"},
        {ErrorCode::USER_SESSION_CACHE_ERROR, "会话缓存保存失败"},
        {ErrorCode::USER_SESSION_DELETE_ERROR, "会话删除失败"},
        {ErrorCode::USER_SESSION_INVALID, "会话无效或已过期"},
        {ErrorCode::USER_SAVE_VERIFY_CODE_FAILED, "保存验证码失败"},
        {ErrorCode::USER_VERIFY_CODE_EXPIRED, "验证码已过期"},
        {ErrorCode::USER_VERIFY_CODE_ERROR, "验证码错误"},
        {ErrorCode::USER_LOGIN_FAILED, "登录失败"},
        {ErrorCode::USER_SESSION_LOGIN_FAILED, "会话登录失败"},
        {ErrorCode::USER_EMAIL_LOGIN_PARAM_ERROR, "邮箱登录参数错误，邮箱、验证码、验证码id为空"},
        {ErrorCode::USER_LOGOUT_FAILED, "退出登录失败"},
        {ErrorCode::USER_SAVE_USER_INFO_FAILED, "保存用户信息失败"},
        {ErrorCode::USER_NOT_FOUND, "用户不存在"},
        {ErrorCode::USER_NICKNAME_EMPTY, "昵称不能为空"},
        {ErrorCode::USER_NICKNAME_EXIST, "昵称已存在"},
        {ErrorCode::USER_EMAIL_EMPTY, "邮箱不能为空"},
        {ErrorCode::USER_EMAIL_EXIST, "邮箱已存在"},
        {ErrorCode::USER_REGISTER_PARAM_ERROR, "注册参数错误，昵称或邮箱不能为空或已存在，密码长度必须大于等于6位，且不能包含空格"},
        {ErrorCode::USER_GET_USER_INFO_PARAM_ERROR, "获取用户信息参数错误，用户Id不能为空或已过期"},

        // ===== 文件子服务错误码描述符 =====
        {ErrorCode::FILE_PARAM_INVALID, "参数无效"},
        {ErrorCode::FILE_NOT_FOUND, "文件不存在"},
        {ErrorCode::FILE_UPLOAD_FASTDFS_FAILED, "文件上传FastDFS失败"},
        {ErrorCode::FILE_SAVE_LOCAL_FAILED, "文件保存本地失败"},
        {ErrorCode::FILE_DELETE_FAILED, "文件删除失败"},
        {ErrorCode::FILE_INFO_SAVE_FAILED, "文件信息保存失败"},
        {ErrorCode::FILE_EXCEL_PARSE_FAILED, "Excel文件解析失败"},
        {ErrorCode::FILE_SQLITE_UPLOAD_FAILED, "SQLite文件上传失败"},
        {ErrorCode::FILE_PERMISSION_DENIED, "文件权限被拒绝"},
        {ErrorCode::FILE_WORKSHEET_SAVE_FAILED, "Worksheet信息保存失败"},
        {ErrorCode::FILE_UPLOAD_EXCEED_MAX_SIZE, "文件大小超过限制"},
        {ErrorCode::FILE_SESSION_INVALID, "会话无效或已过期"},
        {ErrorCode::FILE_FILEID_EMPTY, "文件ID为空"},
        {ErrorCode::FILE_SQLITE_FILE_NOT_FOUND, "SQLite文件不存在"},
        {ErrorCode::FILE_EXCEL_WORKSHEETS_GET_FAILED, "获取Excel工作表列表失败"},
        {ErrorCode::FILE_STORAGE_SERVICE_FAILED, "存储子服务调用失败"},

        // ===== 数据库子服务错误码描述符 =====
        {ErrorCode::DB_PARAM_INVALID, "参数无效"},
        {ErrorCode::DB_CONNECTION_FAILED, "数据库连接失败"},
        {ErrorCode::DB_CONNECTION_NOT_EXISTS, "数据库连接不存在"},
        {ErrorCode::DB_CONNECTION_INVALID, "数据库连接无效"},
        {ErrorCode::DB_SQL_EXECUTE_FAILED, "SQL语句执行失败"},
        {ErrorCode::DB_TABLE_NOT_FOUND, "表不存在"},
        {ErrorCode::DB_TEMP_TABLE_CREATE_FAILED, "临时表创建失败"},
        {ErrorCode::DB_BACKUP_TABLE_FAILED, "备份表失败"},
        {ErrorCode::DB_SQLITE_DOWNLOAD_FAILED, "SQLite文件下载失败"},
        {ErrorCode::DB_TEMP_TABLE_NOT_FOUND, "临时表不存在"},
        {ErrorCode::DB_TEMP_TABLE_DELETE_FAILED, "临时表删除失败"},
        {ErrorCode::DB_SAMPLE_DATA_GET_FAILED, "获取采样数据失败"},
        {ErrorCode::DB_TABLE_DATA_GET_FAILED, "获取表数据失败"},
        {ErrorCode::DB_TABLE_STRUCT_GET_FAILED, "获取表结构失败"},
        {ErrorCode::DB_IMPORT_DATA_FAILED, "导入数据失败"},
        {ErrorCode::DB_DROP_TABLE_FAILED, "删除表失败"},
        {ErrorCode::DB_USER_ALL_CONN_DELETE_FAILED, "删除用户所有连接失败"},

        // ===== Excel解析子服务错误码描述符 =====
        {ErrorCode::EXCEL_FILE_PATH_INVALID, "文件路径无效"},
        {ErrorCode::EXCEL_FILE_OPEN_FAILED, "文件打开失败"},
        {ErrorCode::EXCEL_WORKSHEET_NOT_FOUND, "工作表不存在"},
        {ErrorCode::EXCEL_PARSE_FAILED, "Excel解析失败"},
        {ErrorCode::EXCEL_DATA_INVALID, "Excel数据无效"},

        // ===== 通知子服务错误码描述符 =====
        {ErrorCode::NOTIFY_PARAM_EMPTY, "参数不能为空"},
        {ErrorCode::NOTIFY_SEND_FAILED, "邮件发送失败"},
        {ErrorCode::NOTIFY_EMAIL_INVALID, "邮箱地址无效"},
        {ErrorCode::NOTIFY_CODE_INVALID, "验证码无效"},
        {ErrorCode::NOTIFY_SUBJECT_INVALID, "邮件主题无效"},

        // ===== AI子服务错误码描述符 =====
        {ErrorCode::AI_PARAM_INVALID, "参数无效"},
        {ErrorCode::AI_SESSION_CREATE_ERROR, "会话创建失败"},
        {ErrorCode::AI_SESSION_SAVE_ERROR, "会话保存失败"},
        {ErrorCode::AI_SESSION_NOT_FOUND, "会话不存在"},
        {ErrorCode::AI_SESSION_PERMISSION_DENIED, "会话权限被拒绝"},
        {ErrorCode::AI_GET_MODELS_FAILED, "获取模型列表失败"},
        {ErrorCode::AI_SEND_MESSAGE_FAILED, "发送消息失败"},
        {ErrorCode::AI_SEND_MESSAGE_NOT_IMPLEMENTED, "发送消息功能未实现"},
        {ErrorCode::AI_MODEL_NOT_AVAILABLE, "模型不可用"},
        {ErrorCode::AI_UPDATE_SESSION_FILE_FAILED, "更新Excel文件和聊天会话关联失败"},
        {ErrorCode::AI_CHATSESSION_NOT_OWNED_BY_USER, "聊天会话不属于当前用户"},

        // ===== 网关子服务错误码描述符（后续添加，如：{ErrorCode::GATEWAY_CONNECTION_FAILED, "网关连接失败"}）=====
    };

    // 查找错误码对应的描述符，找到则返回，否则返回"未知错误"
    auto it = errorCodeMap.find(code);
    if (it != errorCodeMap.end()) {
        return it->second;
    }
    return "未知错误";
}

/**
 * 获取错误码所属的子服务名称
 *   code: 错误码，ErrorCode枚举类中的值
 *   返回值：std::string，错误码所属的子服务名称（gatewayService/userService/fileService/
 *           dbService/excelService/notifyService/aiService）；错误码为SUCCESS时返回"成功"；
 *           错误码不属于任何子服务范围时返回"未知服务"
 */
std::string getServiceName(ErrorCode code)
{
    // 将错误码转换为整数值，便于判断所属子服务的取值范围
    int value = static_cast<int>(code);

    // 错误码为SUCCESS时表示操作成功，操作并未涉及任何子服务
    if (code == ErrorCode::SUCCESS) {
        return "成功";
    }

    // 按子服务错误码范围判断所属子服务，返回对应子服务名称
    if (value >= 100 && value <= 199) {
        return "userService";       //  用户子服务
    }
    if (value >= 200 && value <= 299) {
        return "fileService";       //  文件子服务
    }
    if (value >= 300 && value <= 399) {
        return "dbService";         //  数据库子服务
    }
    if (value >= 400 && value <= 499) {
        return "excelService";      //  Excel解析子服务
    }
    if (value >= 500 && value <= 599) {
        return "notifyService";     //  通知子服务
    }
    if (value >= 600 && value <= 699) {
        return "aiService";         //  AI子服务
    }
    if (value >= 700 && value <= 799) {
        return "gatewayService";    //  网关子服务
    }

    // 错误码不属于任何子服务范围，返回"未知服务"
    return "未知服务";
}

/**
 * 构造函数：接收一个错误码，并组装格式为"[服务名称]: 错误描述符"的异常信息
 *   errorCode: 错误码，ErrorCode枚举类中的值
 */
Chat2DataException::Chat2DataException(ErrorCode errorCode)
    : m_errorCode(errorCode)
{
    // 组装异常信息：服务名称由getServiceName获取，错误描述符由error2String获取
    m_message = "[" + getServiceName(errorCode) + "]: " + error2String(errorCode);
}

/**
 * 获取异常信息（重写std::exception::what）
 *   返回值：const char*，格式为："[服务名称]: 错误描述符"
 */
const char* Chat2DataException::what() const noexcept
{
    // 返回构造时组装的异常信息，保证多次调用结果一致
    return m_message.c_str();
}

/**
 * 获取错误码
 *   返回值：ErrorCode，异常携带的错误码，即构造时传入的错误码
 */
ErrorCode Chat2DataException::getErrorCode() const noexcept
{
    return m_errorCode;
}

}  // namespace chat2Data
