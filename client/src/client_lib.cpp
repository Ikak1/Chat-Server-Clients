/**
    \file client_lib.cpp
    \brief Реализация функций сетевого взаимодействия и определение констант.
 */
#include <sys/socket.h>

#include <algorithm>
#include <cstring>
#include <iostream>

#include "client.h"
const int PORT = 8080;
const std::string SERVER_IP = "127.0.0.1";
const int BUFFER_SIZE = 1024;
std::atomic<bool> running{true};
void sendToServer(int sockFd, const std::string &message) {
    if (send(sockFd, message.c_str(), message.size(), 0) < 0) {
        throw std::runtime_error("[!] Ошибка отправки");
    }
}
void receiveThread(int sockFd) {
    try {
        char buffer[BUFFER_SIZE];
        while (running) {
            memset(buffer, 0, BUFFER_SIZE);
            int bytes = recv(sockFd, buffer, BUFFER_SIZE - 1, 0);
            if (bytes <= 0) {
                if (running) {
                    throw std::runtime_error("[!] Соединение с сервером потеряно");
                }
                break;
            }
            std::cout << "\r" << std::string(80, ' ') << "\r";
            std::cout << buffer;
            std::cout.flush();
        }
    } catch (const std::runtime_error &e) {
        std::cout << "\n" << e.what() << "\n";
        running = false;
    }
}

void sendThread(int sockFd) {
    try {
        std::string input;
        while (running) {
            if (!std::getline(std::cin, input))
                break;
            if (!running)
                break;
            if (input.empty())
                continue;
            input += "\n";
            sendToServer(sockFd, input + "\n");
            std::string trimmed = input;
            trimmed.erase(std::remove_if(trimmed.begin(), trimmed.end(), [](char c) { return c == '\n' || c == '\r'; }),
                          trimmed.end());
            if (trimmed == "/quit") {
                running = false;
                break;
            }
        }
    } catch (const std::runtime_error &e) {
        std::cout << e.what() << "\n";
        running = false;
    }
}