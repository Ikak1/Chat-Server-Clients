#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <sys/socket.h>
#include <unistd.h>

#include <fstream>

#include "doctest/doctest.h"
#include "server.h"
void resetState() {
    clients.clear();
    if (logFile.is_open())
        logFile.close();
}
void makePair(int fds[2]) { REQUIRE(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0); }
std::string readFrom(int fd) {
    char buf[1024]{};
    recv(fd, buf, sizeof(buf) - 1, 0);
    return std::string(buf);
}
void openTestLog() {
    logFile.open("test_chat_log.txt", std::ios::app);
    REQUIRE(logFile.is_open());
}
TEST_CASE("findFdByNickname - сущ польз") {
    resetState();
    clients = {{10, "Alice"}, {11, "Bob"}};
    CHECK(findFdByNickname("Alice") == 10);
    CHECK(findFdByNickname("Bob") == 11);
}
TEST_CASE("findFdByNickname - не сущ") {
    resetState();
    clients = {{10, "Alice"}};
    CHECK(findFdByNickname("Ghost") == -1);
}
TEST_CASE("findFdByNickname - пустой список клиентов") {
    resetState();
    CHECK(findFdByNickname("Anyone") == -1);
}
TEST_CASE("writeLog - файл не открыт") {
    resetState();
    CHECK_THROWS_AS(writeLog("test message"), std::runtime_error);
}
TEST_CASE("writeLog - файл открыт") {
    resetState();
    openTestLog();
    CHECK_NOTHROW(writeLog("hello from test"));
    logFile.close();
}
TEST_CASE("sendTo - нет сущ пользователь") { CHECK_THROWS_AS(sendTo(-1, "hello"), std::runtime_error); }
TEST_CASE("sendTo - успешная отправка") {
    int fds[2];
    makePair(fds);

    CHECK_NOTHROW(sendTo(fds[0], "hello"));
    CHECK(readFrom(fds[1]) == "hello");

    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("handleCommand - /pm без аргументов") {
    resetState();
    int fds[2];
    makePair(fds);
    Client sender{fds[0], "Alice"};
    CHECK_THROWS_AS(handleCommand("/pm", sender), std::runtime_error);
    close(fds[0]);
    close(fds[1]);
}

TEST_CASE("handleCommand - /pm не сущ пользователь") {
    resetState();
    int fds[2];
    makePair(fds);
    Client sender{fds[0], "Alice"};
    CHECK_THROWS_AS(handleCommand("/pm Bob hello", sender), std::runtime_error);
    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("handleCommand - /pm успешная отправка") {
    resetState();
    openTestLog();
    int senderFds[2], targetFds[2];
    makePair(senderFds);
    makePair(targetFds);
    clients = {{senderFds[0], "Alice"}, {targetFds[0], "Bob"}};
    Client sender{senderFds[0], "Alice"};
    CHECK_NOTHROW(handleCommand("/pm Bob secret msg", sender));
    std::string toBob = readFrom(targetFds[1]);
    CHECK(toBob.find("secret msg") != std::string::npos);
    CHECK(toBob.find("Alice") != std::string::npos);
    std::string toAlice = readFrom(senderFds[1]);
    CHECK(toAlice.find("secret msg") != std::string::npos);
    close(senderFds[0]);
    close(senderFds[1]);
    close(targetFds[0]);
    close(targetFds[1]);
    logFile.close();
}
TEST_CASE("handleCommand - /rename без ника") {
    resetState();
    int fds[2];
    makePair(fds);
    clients.push_back({fds[0], "OldNick"});
    Client sender{fds[0], "OldNick"};
    CHECK_THROWS_AS(handleCommand("/rename", sender), std::runtime_error);
    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("handleCommand - /rename занят ник") {
    resetState();
    int fds[2];
    makePair(fds);
    clients = {{fds[0], "Alice"}, {99, "Bob"}};
    Client sender{fds[0], "Alice"};

    CHECK_THROWS_AS(handleCommand("/rename Bob", sender), std::runtime_error);

    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("handleCommand - /rename успешная смена") {
    resetState();
    openTestLog();
    int fds[2];
    makePair(fds);
    clients = {{fds[0], "OldName"}};
    Client sender{fds[0], "OldName"};
    CHECK_NOTHROW(handleCommand("/rename NewName", sender));
    CHECK(sender.nickname == "NewName");
    CHECK(findFdByNickname("NewName") == fds[0]);
    close(fds[0]);
    close(fds[1]);
    logFile.close();
}
TEST_CASE("handleCommand - неизвестная команда") {
    resetState();
    int fds[2];
    makePair(fds);
    Client sender{fds[0], "User"};
    CHECK_THROWS_AS(handleCommand("/foobar", sender), std::runtime_error);
    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("handleCommand - /help успешная отправка") {
    resetState();
    int fds[2];
    makePair(fds);
    Client sender{fds[0], "User"};
    CHECK_NOTHROW(handleCommand("/help", sender));
    std::string reply = readFrom(fds[1]);
    CHECK(reply.find("/list") != std::string::npos);
    CHECK(reply.find("/pm") != std::string::npos);
    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("handleCommand - /list показывает онлайн список") {
    resetState();
    int fds[2];
    makePair(fds);
    clients = {{fds[0], "Alice"}, {99, "Bob"}};
    Client sender{fds[0], "Alice"};
    CHECK_NOTHROW(handleCommand("/list", sender));
    std::string reply = readFrom(fds[1]);
    CHECK(reply.find("Alice") != std::string::npos);
    CHECK(reply.find("Bob") != std::string::npos);
    CHECK(reply.find("2") != std::string::npos);
    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("broadcast - шлёт всем кроме отправителя") {
    resetState();
    openTestLog();
    int senderFds[2], otherFds[2];
    makePair(senderFds);
    makePair(otherFds);
    clients = {{senderFds[0], "Alice"}, {otherFds[0], "Bob"}};
    CHECK_NOTHROW(broadcast("hello all", senderFds[0]));
    CHECK(readFrom(otherFds[1]) == "hello all");
    char buf[64]{};
    recv(senderFds[1], buf, sizeof(buf), MSG_DONTWAIT);
    CHECK(std::string(buf).empty());
    close(senderFds[0]);
    close(senderFds[1]);
    close(otherFds[0]);
    close(otherFds[1]);
    logFile.close();
}

TEST_CASE("broadcast - неправильный клиент") {
    resetState();
    openTestLog();
    clients = {{10, "Alice"}, {-1, "BadClient"}};
    CHECK_THROWS_AS(broadcast("msg", 10), std::runtime_error);
    logFile.close();
}

TEST_CASE("broadcast - лог закрыт") {
    resetState();
    int fds[2];
    makePair(fds);
    clients = {{fds[0], "Alice"}};
    CHECK_THROWS_AS(broadcast("msg", -999), std::runtime_error);
    close(fds[0]);
    close(fds[1]);
}
TEST_CASE("broadcastAll - шлёт всем") {
    resetState();
    openTestLog();
    int fds1[2], fds2[2];
    makePair(fds1);
    makePair(fds2);
    clients = {{fds1[0], "Alice"}, {fds2[0], "Bob"}};
    CHECK_NOTHROW(broadcastAll("everyone sees this"));
    CHECK(readFrom(fds1[1]) == "everyone sees this");
    CHECK(readFrom(fds2[1]) == "everyone sees this");
    close(fds1[0]);
    close(fds1[1]);
    close(fds2[0]);
    close(fds2[1]);
    logFile.close();
}
TEST_CASE("broadcastAll - лог закрыт") {
    resetState();
    int fds[2];
    makePair(fds);
    clients = {{fds[0], "Alice"}};
    CHECK_THROWS_AS(broadcastAll("msg"), std::runtime_error);
    close(fds[0]);
    close(fds[1]);
}
