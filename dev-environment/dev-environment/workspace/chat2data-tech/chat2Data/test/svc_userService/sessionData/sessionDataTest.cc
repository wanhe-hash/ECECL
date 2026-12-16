#include <gtest/gtest.h>
#include <iostream>
#include <string>
#include <memory>
#include <bite_scaffold/log.h>
#include <bite_scaffold/odb.h>
#include <bite_scaffold/redis.h>
#include "../../../data/sessionData.h"
#include "../../../svc_aiService/svc_userService/common.h"

namespace {

const biteodb::mysql_settings MYSQL_CONFIG = {
    .host = "192.168.150.129",
    .user = "root",
    .passwd = "123456",
    .db = "chat2Data",
    .cset = "utf8mb4",
    .port = 3306,
    .connection_pool_size = 3
};

const biteredis::redis_settings REDIS_CONFIG = {
    .db = 0,
    .port = 6379,
    .host = "192.168.150.129",
    .user = "default",
    .passwd = "123456",
    .connection_pool_size = 3
};

class SessionDataTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::shared_ptr<odb::database> db = biteodb::DBFactory::mysql(MYSQL_CONFIG);
        std::shared_ptr<sw::redis::Redis> redis = biteredis::RedisFactory::create(REDIS_CONFIG);
        _sessionData = std::make_shared<userService::SessionData>(db, redis);
    }

    void TearDown() override {
        if (_sessionData) {
            try {
                _sessionData->deleteSessionFromCache("test_session_001");
            } catch (const std::exception& e) {
                std::cerr << "Cleanup error: " << e.what() << std::endl;
            }
        }
    }

    std::shared_ptr<userService::SessionData> _sessionData;
};

TEST_F(SessionDataTest, SaveSessionToDb_Success) {
    userService::SessionInfo sessionInfo;
    sessionInfo._sessionId = "test_session_001";
    sessionInfo._userId = "test_user_001";

    bool result = _sessionData->saveSessionToDb(sessionInfo);
    EXPECT_TRUE(result);
}

TEST_F(SessionDataTest, GetSessionBySessionIdFromDb_Success) {
    //_sessionData->saveSessionToDb("test_session_001", "test_user_001");

    auto sessionOpt = _sessionData->getSessionBySessionIdFromDb("test_session_001");
    ASSERT_TRUE(sessionOpt.has_value());

    auto& session = sessionOpt.value();
    EXPECT_EQ(session._sessionId, "test_session_001");
    EXPECT_EQ(session._userId, "test_user_001");
}

TEST_F(SessionDataTest, GetSessionBySessionIdFromDb_NotFound) {
    auto sessionOpt = _sessionData->getSessionBySessionIdFromDb("non_existent_session");
    EXPECT_FALSE(sessionOpt.has_value());
}

TEST_F(SessionDataTest, DeleteSessionFromDb_Success) {
    //_sessionData->saveSessionToDb("test_session_001", "test_user_001");

    bool result = _sessionData->deleteSessionFromDb("test_session_001");
    EXPECT_TRUE(result);

    auto sessionOpt = _sessionData->getSessionBySessionIdFromDb("test_session_001");
    EXPECT_FALSE(sessionOpt.has_value());
}

TEST_F(SessionDataTest, SaveSessionToCache_Success) {
    userService::SessionInfo sessionInfo;
    sessionInfo._sessionId = "test_session_001";
    sessionInfo._userId = "test_user_001";

    bool result = _sessionData->saveSessionToCache(sessionInfo);
    EXPECT_TRUE(result);

    auto sessionOpt = _sessionData->getSessionFromCache("test_session_001");
    ASSERT_TRUE(sessionOpt.has_value());
    EXPECT_EQ(sessionOpt.value()._userId, "test_user_001");
}

TEST_F(SessionDataTest, GetSessionFromCache_Success) {
    userService::SessionInfo sessionInfo;
    sessionInfo._sessionId = "test_session_001";
    sessionInfo._userId = "test_user_001";

    _sessionData->saveSessionToCache(sessionInfo);

    auto sessionOpt = _sessionData->getSessionFromCache("test_session_001");
    ASSERT_TRUE(sessionOpt.has_value());
    EXPECT_EQ(sessionOpt.value()._sessionId, "test_session_001");
    EXPECT_EQ(sessionOpt.value()._userId, "test_user_001");
}

TEST_F(SessionDataTest, GetSessionFromCache_NotFound) {
    auto sessionOpt = _sessionData->getSessionFromCache("non_existent_session");
    EXPECT_FALSE(sessionOpt.has_value());
}

TEST_F(SessionDataTest, DeleteSessionFromCache_Success) {
    userService::SessionInfo sessionInfo;
    sessionInfo._sessionId = "test_session_001";
    sessionInfo._userId = "test_user_001";

    _sessionData->saveSessionToCache(sessionInfo);

    _sessionData->deleteSessionFromCache("test_session_001");

    auto sessionOpt = _sessionData->getSessionFromCache("test_session_001");
    EXPECT_FALSE(sessionOpt.has_value());
}

} // namespace

int main(int argc, char** argv) {
    // 初始化日志库
    bitelog::bitelog_init();
    // 初始化gtest测试框架
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}