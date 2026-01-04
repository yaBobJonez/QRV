add_library(jsoncons INTERFACE)
add_library(jsoncons::jsoncons ALIAS jsoncons)

target_include_directories(jsoncons
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/jsoncons
)