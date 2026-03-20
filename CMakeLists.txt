cmake_minimum_required(VERSION 4.0)
include(FetchContent)

project(croc
    LANGUAGES CXX
    VERSION 0.0.1
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(SRC_DIR "src")
set(EXTERNAL_DIR "external")

set(ASIO_DIR ${EXTERNAL_DIR}/asio)

#region compress
set(compress_INCLUDES ${SRC_DIR}/compress)
file(GLOB compress_SOURCES "${SRC_DIR}/compress/*.cpp")
add_library(
    compress
    STATIC
    ${compress_SOURCES}
)
target_include_directories(
    compress
    PUBLIC
    compress_INCLUDES
)
#endregion compress

#region comm
set(comm_INCLUDES ${SRC_DIR}/comm)
file(GLOB comm_SOURCES "${SRC_DIR}/comm/*.hpp")
add_library(
    comm
    INTERFACE
    # ${comm_SOURCES}
)
target_include_directories(
    comm
    INTERFACE
    ${ASIO_DIR}/asio/include
    ${comm_INCLUDES}
)
#endregion comm

#region client
file(GLOB client_SOURCES "${SRC_DIR}/client/*.hpp")
set(client_INCLUDES ${SRC_DIR}/client)
add_library(
    client
    INTERFACE
    # ${client_SOURCES}
)
target_link_libraries(
    client
    INTERFACE
    compress
    comm
)
target_include_directories(
    client
    INTERFACE
    ${client_INCLUDES}
)
#endregion client

#region server
file(GLOB server_SOURCES "${SRC_DIR}/server/*.hpp")
set(server_INCLUDES ${SRC_DIR}/server)
add_library(
    server
    INTERFACE
    ${server_SOURCES}
)
target_link_libraries(
    server
    INTERFACE
    compress
    comm
)
target_include_directories(
    server
    INTERFACE
    ${server_INCLUDES}
)
#endregion server

#region cxxcroc
add_executable(
    cxxcroc
    ${SRC_DIR}/cli/cli.cpp
)
target_link_libraries(
    cxxcroc
    PRIVATE
    CLI11::CLI11
    client
    server
)
#endregion cxxcroc


#region CLI11
#Intro cli args parser
FetchContent_Declare(
    cli11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.6.2
)
FetchContent_MakeAvailable(cli11)
#endregion
