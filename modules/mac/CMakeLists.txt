add_library(jarvis_mac
    src/app_catalog.cpp
    src/mac_module.cpp
    src/process.cpp
)
add_library(jarvis::mac ALIAS jarvis_mac)

target_include_directories(jarvis_mac
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(jarvis_mac
    PUBLIC jarvis::core
)

jarvis_set_warnings(jarvis_mac)
