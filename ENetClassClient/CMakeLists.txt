cmake_minimum_required(VERSION 3.16)

project(ENetClassClient VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. 指定路径
set(OPENSSL_ROOT_DIR "D:/Axiangmu/wangke/ENetClassClient/openssl")
set(ZLIB_ROOT "D:/Axiangmu/wangke/ENetClassClient/zlib")

# 2. 查找库
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Quick Qml QuickControls2)

qt_standard_project_setup()

qt_add_executable(appENetClassClient
    main.cpp
    enetwork.cpp
    enetwork.h
    algorithm.cpp
    algorithm.h
    res.qrc
)

# 后续的qml文件添加
qt_add_qml_module(appENetClassClient
    URI ENetClassClient
    VERSION 1.0
    QML_FILES
        Main.qml
        ESplashScreen.qml
        ELoginWindow.qml
        ELoginButton.qml
        EPlayerWindow.qml
        ETitlebar.qml
        EHandset.qml
        ELessionList.qml
        ESqlite3.qml
        SOURCES algorithm.cpp algorithm.h

)

# # 这里添加资源（pictures, music, font 所有资源都在 res.qrc）
# qt_add_resources(appENetClassClient "Resources"
#     PREFIX /
#     FILES
#         res.qrc

# )

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appENetClassClient PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appENetClassClient
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)


target_link_libraries(appENetClassClient
    PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
)

include(GNUInstallDirs)
install(TARGETS appENetClassClient
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
