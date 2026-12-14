cmake_minimum_required(VERSION 3.20)
project(PromilleWebApp CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(PromilleWebApp backend/main.cpp)

# Kerrotaan kääntäjälle mistä httplib.h ja json.hpp löytyvät
target_include_directories(PromilleWebApp PRIVATE backend/include)

# Etsitään MSYS2/MinGW:n SQLite3 ja säikeet
find_package(SQLite3 REQUIRED)
find_package(Threads REQUIRED)

target_link_libraries(PromilleWebApp PRIVATE SQLite::SQLite3 Threads::Threads)

# Windows / MinGW -kohtaiset määritykset (CreateFile2 ja Winsock)
if(WIN32)
    target_compile_definitions(PromilleWebApp PRIVATE _WIN32_WINNT=0x0A00 WINVER=0x0A00)
    target_link_libraries(PromilleWebApp PRIVATE ws2_32 crypt32)
endif()