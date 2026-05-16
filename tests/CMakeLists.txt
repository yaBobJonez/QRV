enable_testing()

find_package(Qt6 REQUIRED COMPONENTS Test)


qt_add_executable(ModelTest
    WIN32 MACOSX_BUNDLE
    tst_model.cpp
    ../include/model.h
    ../include/devices.h
    ../include/driver.h
    ../src/model.cpp
    ../src/devices.cpp
    ../src/driver.cpp
)
target_include_directories(ModelTest PRIVATE ../include)
target_link_libraries(ModelTest
    PRIVATE
        Qt::Test
        Qt::Core
        Qt::Widgets
        Qt::Network
        jsoncons
        tomlplusplus::tomlplusplus
)

qt_add_executable(DriverTest
    WIN32 MACOSX_BUNDLE
    tst_driver.cpp
    TestDriver.toml
    ../include/devices.h
    ../include/driver.h
    ../src/devices.cpp
    ../src/driver.cpp
)
target_include_directories(DriverTest PRIVATE ../include)
target_link_libraries(DriverTest
    PRIVATE
        Qt::Test
        Qt::Core
        Qt::Widgets
        Qt::Network
        jsoncons
        tomlplusplus::tomlplusplus
)

qt_add_executable(DeviceDialogsTest
    WIN32 MACOSX_BUNDLE
    tst_dialogs.cpp
    TestDriver.toml
    ../include/deviceDialog.h
    ../include/nvrDialog.h
    ../include/channelDialog.h
    ../include/devices.h
    ../include/driver.h
    ../src/deviceDialog.cpp
    ../src/nvrDialog.cpp
    ../src/channelDialog.cpp
    ../src/devices.cpp
    ../src/driver.cpp
)
target_include_directories(DeviceDialogsTest PRIVATE ../include)
set_target_properties(DeviceDialogsTest PROPERTIES AUTOUIC_SEARCH_PATHS "../forms")
target_link_libraries(DeviceDialogsTest
    PRIVATE
        Qt::Test
        Qt::Core
        Qt::Widgets
        Qt::Network
        jsoncons
        tomlplusplus::tomlplusplus
)

qt_add_executable(LayoutTest
    WIN32 MACOSX_BUNDLE
    tst_layout.cpp
    ../include/gridPager.h
    ../include/viewGrid.h
    ../include/videoWidget.h
    ../include/renderThread.h
    ../include/model.h
    ../include/devices.h
    ../include/driver.h
    ../include/viewPropertiesDialog.h
    ../include/pagePropertiesDialog.h
    ../src/gridPager.cpp
    ../src/viewGrid.cpp
    ../src/videoWidget.cpp
    ../src/renderThread.cpp
    ../src/model.cpp
    ../src/devices.cpp
    ../src/driver.cpp
    ../src/viewPropertiesDialog.cpp
    ../src/pagePropertiesDialog.cpp
)
target_include_directories(LayoutTest PRIVATE ../include)
set_target_properties(LayoutTest PROPERTIES AUTOUIC_SEARCH_PATHS "../forms")
target_link_libraries(LayoutTest
    PRIVATE
        Qt::Test
        Qt::Core
        Qt::Widgets
        Qt::Network
        PkgConfig::GStreamer
        jsoncons
        tomlplusplus::tomlplusplus
)


add_test(NAME Model COMMAND ModelTest)
add_test(NAME Driver COMMAND DriverTest)
add_test(NAME Dialogs COMMAND DeviceDialogsTest)
add_test(NAME Layout COMMAND LayoutTest)
