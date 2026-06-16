add_executable(chat_server server.cpp)
target_link_libraries(chat_server PRIVATE server_lib)
add_executable(chat_client client.cpp)
target_link_libraries(chat_client PRIVATE client_lib)