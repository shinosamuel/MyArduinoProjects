cmake_minimum_required(VERSION 3.16)
project(rpc_demo_call LANGUAGES CXX)

find_package(Threads REQUIRED)

add_executable(MainApp
    mpu/MainApp.cpp
    mpu/led_controller.cpp
    mpu/gpio_controller.cpp
)

target_compile_features(MainApp PRIVATE cxx_std_17)
target_include_directories(MainApp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/rpclib)
target_link_libraries(MainApp PRIVATE Threads::Threads)
