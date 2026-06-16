#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <sys/socket.h>
#include <unistd.h>

#include "client.h"
#include "doctest/doctest.h"
TEST_CASE("sendToServer -  битый дескриптор") { CHECK_THROWS_AS(sendToServer(-1, "hello\n"), std::runtime_error); }
TEST_CASE("sendToServer - рабочий дескриптор") {
    int fds[2];
    REQUIRE(socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
    CHECK_NOTHROW(sendToServer(fds[0], "hello\n"));
    char buf[64]{};
    recv(fds[1], buf, sizeof(buf) - 1, 0);
    CHECK(std::string(buf) == "hello\n");
    close(fds[0]);
    close(fds[1]);
}