#include <bite_scaffold/mail.h>
#include <bite_scaffold/log.h>
#include <string>

int main(){
    // 1. 初始化日志器
    bitelog::bitelog_init();
    // 2. 设置邮箱配置（账号与 SMTP 授权码请替换为你自己的）
    bitecode::mail_settings settings = {
        .username = "CHANGE_ME@163.com",
        .password = "CHANGE_ME",
        .url = "smtps://smtp.163.com:465",
        .from = "CHANGE_ME@163.com",
    };

    // 3. 创建邮件客户端并发送邮件（收件人请替换为你自己的）
    bitecode::MailClient mailClient(settings);
    mailClient.send("CHANGE_ME@qq.com", "123456");
    return 0;
}