cmake_minimum_required(VERSION 3.10)
project(delivery_system)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/third_party)

find_package(CURL REQUIRED)
include_directories(${CURL_INCLUDE_DIRS})

find_package(PostgreSQL REQUIRED)
include_directories(${PostgreSQL_INCLUDE_DIRS})

find_library(PQXX_LIB pqxx)
find_library(PQ_LIB pq)

if(NOT PQXX_LIB)
    message(FATAL_ERROR "libpqxx non trovata")
endif()

add_executable(order_service
    order_service/src/order_service.cpp
    order_service/src/osrm_client.cpp
    order_service/src/highlight_client.cpp
    order_service/src/data_access.cpp
)

target_include_directories(order_service PRIVATE order_service/src)

target_link_libraries(order_service
    ${CURL_LIBRARIES}
    ${PQXX_LIB}
    ${PQ_LIB}
)
