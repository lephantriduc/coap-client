cmake_minimum_required(VERSION 3.15)
project(coap_client)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# libcoap
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBCOAP REQUIRED IMPORTED_TARGET libcoap-3-openssl)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/CoapClient.cpp
    src/Sender.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    PkgConfig::LIBCOAP
)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
) 
