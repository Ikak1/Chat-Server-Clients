#ifndef SERVER_H
#define SERVER_H
/**
    \file
    \brief Заголовочный файл многопоточного TCP-сервера чата.

    Содержит объявления конфигурационных констант, структуры клиента,
    глобальных контейнеров синхронизации и функций управления чатом.
 */
#include <fstream>
#include <mutex>
#include <string>
#include <vector>
extern const int PORT;             ///< Порт, на котором сервер ожидает входящие соединения.
extern const int MAX_CLIENTS;      ///< Максимальное количество клиентов в очереди прослушивания.
extern const int BUFFER_SIZE;      ///< Размер буфера (в байтах) для чтения сетевых пакетов.
extern const std::string LOG_FILE; ///< Имя файла, в который сохраняется история чата.
extern std::mutex clientsMutex;    ///< Мьютекс для потокобезопасного доступа к
                                   ///< вектору клиентов.
extern std::ofstream logFile;      ///< Объект файлового потока для записи логов программы.
/**
    \brief Структура, представляющая подключенного к серверу пользователя.
 */
struct Client {
    int fd;               ///< дескриптор клиента
    std::string nickname; ///< Ник клиента
};
extern std::vector<Client> clients; ///< Динамический массив (вектор) всех активных клиентов.
/**
    \brief Получает текущее системное время.
    \return std::string Строка времени в формате "HH:MM:SS".
 */
std::string currentTime();
/**
    \brief Записывает текстовое сообщение в лог-файл с автоматическим указанием
   времени.
    \param message Текст для записи.
    \throws std::runtime_error Если файл логов не открыт или недоступен для
   записи.
 */
void writeLog(const std::string &message);
/**
    \brief Отправляет текстовое сообщение конкретному сокету.
    \param fd Дескриптор сокета получателя.
    \param message Строка данных для отправки.
    \throws std::runtime_error Если системный вызов send завершился с ошибкой.
 */
void sendTo(int fd, const std::string &message);
/**
    \brief Рассылает сообщение всем участникам чата, кроме автора.
    \param message Текст сообщения.
    \param senderFd Дескриптор сокета автора (будет исключен из рассылки).
 */
void broadcast(const std::string &message, int senderFd);
/**
    \brief Рассылает сообщение абсолютно всем подключенным пользователям.
    \details Используется для системных уведомлений (вход/выход/смена ника).
    \param message Текст сообщения.
 */
void broadcastAll(const std::string &message);
/**
    \brief Ищет сокет пользователя по его текстовому никнейму.
    \param nick Никнейм для поиска.
    \return int Дескриптор сокета, если пользователь найден; -1 в противном
   случае.
 */
int findFdByNickname(const std::string &nick);
/**
    \brief Разбирает и обрабатывает пользовательские команды, начинающиеся с
   символа '/'.
    \param cmd Полная строка команды со всеми аргументами.
    \param sender Ссылка на структуру клиента, который отправил команду.
    \throws std::runtime_error Если команда составлена неверно или целевой
   пользователь не найден.
 */
void handleCommand(const std::string &cmd, Client &sender);
/**
    \brief Рабочая функция потока для индивидуального обслуживания клиента.
    \details Выполняет первичную авторизацию (ввод ника), добавляет клиента в
   общий список,в цикле принимает сообщения и корректно удаляет пользователя при
   отключении.
    \param clientFd Дескриптор сокета подключенного клиента.
 */
void handleClient(int clientFd);
#endif