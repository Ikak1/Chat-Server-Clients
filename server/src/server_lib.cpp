/**
    \file
    \brief Реализация функций логики сервера, обработки команд и работы с
   файлами.
 */
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#include "server.h"
const int PORT = 8080;
const int MAX_CLIENTS = 10;
const int BUFFER_SIZE = 1024;
const std::string LOG_FILE = "chat_log.txt";
std::vector<Client> clients;
std::mutex clientsMutex;
std::ofstream logFile;
std::string currentTime() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
    return std::string(buf);
}
void writeLog(const std::string &message) {
    if (!logFile.is_open()) {
        throw std::runtime_error("Лог-файл закрыт");
    }
    logFile << "[" << currentTime() << "] " << message << "\n";
    logFile.flush();
}
void sendTo(int fd, const std::string &message) {
    if (send(fd, message.c_str(), message.size(), 0) < 0) {
        throw std::runtime_error("Ошибка отправки");
    };
}
void broadcast(const std::string &message, int senderFd) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (const auto &c : clients) {
        if (c.fd != senderFd) {
            sendTo(c.fd, message);
        }
    }
    writeLog(message);
}
void broadcastAll(const std::string &message) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (const auto &c : clients) {
        sendTo(c.fd, message);
    }
    writeLog(message);
}
int findFdByNickname(const std::string &nick) {
    for (const auto &c : clients) {
        if (c.nickname == nick)
            return c.fd;
    }
    return -1;
}
void handleCommand(const std::string &cmd, Client &sender) {
    std::istringstream iss(cmd);
    std::string token;
    iss >> token;
    if (token == "/pm") {
        std::string targetNick, text;
        iss >> targetNick;
        std::getline(iss, text);
        if (targetNick.empty() || text.empty()) {
            throw std::runtime_error("[!] Использование: /pm <ник> <текст>");
        }
        std::lock_guard<std::mutex> lock(clientsMutex);
        int targetFd = findFdByNickname(targetNick);
        if (targetFd == -1) {
            throw std::runtime_error("[!] Пользователь " + targetNick + " не найден\n");
        }
        std::string msg = "[ЛС от " + sender.nickname + "]" + text + "\n";
        sendTo(targetFd, msg);
        sendTo(sender.fd, "[ЛС для " + targetNick + "]" + text + "\n");
        writeLog("[ЛС] " + sender.nickname + " -> " + targetNick + ":" + text);
        return;
    }
    if (token == "/help") {
        std::string help = "=== Команды ===\n"
                           "/list — кто онлайн\n"
                           "/pm <ник> <текст>— личное сообщение\n"
                           "/rename <ник> — сменить никнейм\n"
                           "/help — список команд\n"
                           "/quit — выйти из чата\n";
        sendTo(sender.fd, help);
        return;
    }
    if (token == "/list") {
        std::lock_guard<std::mutex> lock(clientsMutex);
        std::string list = "=== Онлайн (" + std::to_string(clients.size()) + ") ===\n";
        for (const auto &c : clients) {
            list += " - " + c.nickname + "\n";
        }
        sendTo(sender.fd, list);
        return;
    }
    if (token == "/rename") {
        std::string newNick;
        iss >> newNick;
        if (newNick.empty()) {
            throw std::runtime_error("[!] Использование: /rename <ник>\n");
        }
        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            if (findFdByNickname(newNick) != -1) {
                throw std::runtime_error("[!] Ник " + newNick + " уже занят\n");
            }
            for (auto &c : clients) {
                if (c.fd == sender.fd) {
                    c.nickname = newNick;
                    break;
                }
            }
        }
        std::string notice = "*** " + sender.nickname + " теперь " + newNick + " ***\n";
        sender.nickname = newNick;
        broadcastAll(notice);
        return;
    }
    throw std::runtime_error("[!] Неизвестная команда. Введите /help\n");
}
void handleClient(int clientFd) {
    char buffer[BUFFER_SIZE];
    sendTo(clientFd, "Введите ваш никнейм: ");
    memset(buffer, 0, BUFFER_SIZE);
    int bytes = recv(clientFd, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        close(clientFd);
        return;
    }
    std::string nickname(buffer);
    nickname.erase(std::remove_if(nickname.begin(), nickname.end(), [](char c) { return c == '\n' || c == '\r'; }),
                   nickname.end());
    if (nickname.empty())
        nickname = "Аноним";
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.push_back({clientFd, nickname});
    }
    std::string joinMsg = nickname + " вошёл в чат \n";
    std::cout << joinMsg;
    broadcastAll(joinMsg);
    Client self{clientFd, nickname};
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        bytes = recv(clientFd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0)
            break;
        std::string message(buffer);
        message.erase(std::remove_if(message.begin(), message.end(), [](char c) { return c == '\n' || c == '\r'; }),
                      message.end());
        if (message.empty())
            continue;
        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            for (const auto &c : clients) {
                if (c.fd == clientFd) {
                    self.nickname = c.nickname;
                    break;
                }
            }
        }
        try {
            if (message == "/quit")
                break;
            if (message[0] == '/') {
                handleCommand(message, self);
            } else {
                std::string msg = "[" + self.nickname + "]: " + message + "\n";
                std::cout << msg;
                broadcast(msg, clientFd);
            }
        } catch (const std::runtime_error &e) {
            sendTo(clientFd, std::string(e.what()) + "\n");
        }
    }
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.erase(
            std::remove_if(clients.begin(), clients.end(), [clientFd](const Client &c) { return c.fd == clientFd; }),
            clients.end());
    }
    std::string leaveMsg = self.nickname + " покинул чат \n";
    std::cout << leaveMsg;
    broadcastAll(leaveMsg);
    close(clientFd);
}