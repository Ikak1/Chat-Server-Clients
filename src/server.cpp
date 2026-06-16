/**
    \file
    \brief Точка входа TCP-сервера.
    \details Инициализирует логирование, настраивает сокет на прослушивание
   порта,принимает входящие подключения от клиентов и распределяет их по
   отдельным независимым потокам.
 */
#include "server.h"

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <thread>
/**
    \brief Главная функция сервера.
    \details Настраивает параметры сокета , связывает его с адресом сервера
   через bind и уходит в бесконечный цикл accept.
    \return int Статус завершения программы (0 — успех, 1 — критический сбой).
 */
int main() {
    try {
        logFile.open(LOG_FILE, std::ios::app);
        if (!logFile.is_open()) {
            throw std::runtime_error("Невозможно открыть лог-файл");
        }
        int serverFd = socket(AF_INET, SOCK_STREAM, 0);
        if (serverFd < 0) {
            throw std::runtime_error(std::string("Сокет не создался"));
        }
        int opt = 1;
        setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY;
        address.sin_port = htons(PORT);
        if (bind(serverFd, (sockaddr *)&address, sizeof(address)) < 0) {
            throw std::runtime_error(std::string("Ошибка bind"));
        }
        if (listen(serverFd, MAX_CLIENTS) < 0) {
            throw std::runtime_error(std::string("Ошибка listen"));
        }
        std::cout << "Сервер запущен на порту " << PORT << "\n";
        writeLog("=== Сервер запущен ===");
        while (true) {
            sockaddr_in clientAddr{};
            socklen_t clientLen = sizeof(clientAddr);
            int clientFd = accept(serverFd, (sockaddr *)&clientAddr, &clientLen);
            if (clientFd < 0) {
                throw std::runtime_error(std::string("Ошибка accept"));
            }
            std::cout << "Новое подключение (fd=" << clientFd << ")\n";
            std::thread(handleClient, clientFd).detach();
        }
        close(serverFd);
        logFile.close();
    } catch (const std::exception &e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}