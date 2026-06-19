cmake_minimum_required(VERSION 3.12)

project(MessageOfTheDay LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS system)
find_package(Threads REQUIRED)

add_library(motd_core
    src/MessageStore.cpp
    src/Logger.cpp
    src/Session.cpp
)

target_include_directories(motd_core PUBLIC src)
target_link_libraries(motd_core PUBLIC Boost::system Threads::Threads)

add_executable(motd-server src/main_server.cpp)
target_link_libraries(motd-server PRIVATE motd_core)

add_executable(motd-client src/main_client.cpp)
target_link_libraries(motd-client PRIVATE Boost::system Threads::Threads)


