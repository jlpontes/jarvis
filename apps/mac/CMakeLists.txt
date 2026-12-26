add_executable(jarvis-mac main.cpp)

target_link_libraries(jarvis-mac
    PRIVATE
        jarvis::core
        jarvis::mac
)

jarvis_set_warnings(jarvis-mac)
