cmake_minimum_required(VERSION 3.28)
project(QRV LANGUAGES CXX)
option(BUILD_TESTS "Build QRV tests" OFF)
option(DEMO_MODE "Mask private details for demonstration" OFF)


include(cmake/CPM.cmake)
find_package(PkgConfig REQUIRED)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network LinguistTools)
pkg_check_modules(GStreamer REQUIRED IMPORTED_TARGET
    gstreamer-1.0
    gstreamer-app-1.0
    gstreamer-pbutils-1.0
)
CPMAddPackage("gh:danielaparker/jsoncons#v1.7.0")
CPMAddPackage("gh:marzer/tomlplusplus#v3.4.0")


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

target_include_directories(QRV PRIVATE "include")

set_target_properties(QRV PROPERTIES AUTOUIC_SEARCH_PATHS "forms")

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
        jsoncons
)


find_program(REDHAT_BASED rpm)
find_program(DEBIAN_BASED dpkg)

install(TARGETS QRV
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(LINUX)
    install(FILES "QRV.desktop" DESTINATION "share/applications")
endif()

qt_generate_deploy_app_script(
    TARGET QRV
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
if(NOT REDHAT_BASED AND NOT DEBIAN_BASED)
    install(SCRIPT ${deploy_script})
endif()


set(CPACK_PACKAGE_NAME "QRV")
set(CPACK_PACKAGE_VENDOR "Mykhailo Stetsiuk")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A video surveillance monitoring software")
set(CPACK_PACKAGE_VERSION_MAJOR "1")
set(CPACK_PACKAGE_VERSION_MINOR "0")
set(CPACK_PACKAGE_VERSION_PATCH "0")
set(CPACK_VERBATIM_VARIABLES TRUE)

if(WIN32)
    set(CPACK_GENERATOR "NSIS")
elseif(REDHAT_BASED)
    set(CPACK_GENERATOR "RPM")
    set(CPACK_RPM_PACKAGE_REQUIRES "libgstfallbackswitch.so()(64bit)")
elseif(DEBIAN_BASED)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "gstreamer1.0-fallbackswitch")
else()
    set(CPACK_GENERATOR "ZIP")
endif()

include(CPack)

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()