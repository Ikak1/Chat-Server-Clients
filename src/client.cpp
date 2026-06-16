/**
    \file  client.cpp
    \brief Точка входа в программу сетевого клиента.

    Файл отвечает за инициализацию сокета, разбор аргументов командной строки,
   установку соединения с сервером и запуск рабочих потоков.
 */
#include "client.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <thread>
/**
    \brief Главная функция программы.
    \param argc Количество аргументов командной строки.
    \param argv Массив аргументов. Опционально argv[1] может содержать IP-адрес
   сервера.
    \return int Итог работы программы (0 — успех, 1 — критическая ошибка).
 */
int main(int argc, char *argv[]) {
    try {
        std::string serverIp = SERVER_IP;
        if (argc >= 2)
            serverIp = argv[1];
        int sockFd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockFd < 0) {
            throw std::runtime_error(std::string("Ошибка создания socket"));
        }
        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(PORT);
        if (inet_pton(AF_INET, serverIp.c_str(), &serverAddr.sin_addr) <= 0) {
            throw std::runtime_error("[!] Неверный IP-адрес: " + serverIp);
        }
        if (connect(sockFd, (sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
            throw std::runtime_error("[!] Не удалось подключиться к " + serverIp + ":" + std::to_string(PORT));
        }
        std::cout << "Подключено к серверу " << serverIp << ":" << PORT << "\n";
        std::thread recv_t(receiveThread, sockFd);
        std::thread send_t(sendThread, sockFd);
        send_t.join();
        running = false;
        shutdown(sockFd, SHUT_RDWR);
        recv_t.join();
        close(sockFd);
        std::cout << "Отключено от сервера\n";
    } catch (const std::exception &e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}