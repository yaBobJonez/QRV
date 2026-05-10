cmake_minimum_required(VERSION 3.19)
project(QRV LANGUAGES CXX)
option(DEMO_MODE "Mask private details for demonstration" OFF)


find_package(PkgConfig REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network LinguistTools)
find_package(tomlplusplus REQUIRED)
pkg_check_modules(GStreamer REQUIRED IMPORTED_TARGET
    gstreamer-1.0
    gstreamer-app-1.0
    gstreamer-pbutils-1.0
)
add_subdirectory(third-party)

qt_standard_project_setup()

qt_add_executable(QRV
    WIN32 MACOSX_BUNDLE
    main.cpp
    src/mainwindow.cpp
    src/driver.cpp
    src/devices.cpp
    src/deviceDialog.cpp
    src/nvrDialog.cpp
    src/cameraDialog.cpp
    src/channelDialog.cpp
    src/model.cpp
    src/renderThread.cpp
    src/videoWidget.cpp
    src/viewGrid.cpp
    src/gridPager.cpp
    src/viewPropertiesDialog.cpp
    src/pagePropertiesDialog.cpp
    include/mainwindow.h
    include/driver.h
    include/devices.h
    include/deviceDialog.h
    include/nvrDialog.h
    include/cameraDialog.h
    include/channelDialog.h
    include/model.h
    include/renderThread.h
    include/videoWidget.h
    include/viewGrid.h
    include/gridPager.h
    include/viewPropertiesDialog.h
    include/pagePropertiesDialog.h
    forms/mainwindow.ui
    forms/deviceDialog.ui
    forms/channelDialog.ui
    forms/viewPropertiesDialog.ui
    forms/pagePropertiesDialog.ui
)

qt_add_resources(QRV "status-images"
    PREFIX "/"
    BASE "resources"
    FILES
        resources/status/online.png
        resources/status/offline.png
        resources/status/unknown.png
)

qt_add_translations(
    TARGETS QRV
    TS_FILES QRV_en_US.ts
)

target_include_directories(QRV PRIVATE ${CMAKE_SOURCE_DIR}/include)

if(DEMO_MODE)
    target_compile_definitions(QRV PRIVATE PRIVACY_MASKS)
endif()

target_link_libraries(QRV
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
        PkgConfig::GStreamer
        tomlplusplus::tomlplusplus
        jsoncons::jsoncons
)

include(GNUInstallDirs)

install(TARGETS QRV
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET QRV
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
