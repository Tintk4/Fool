cmake_minimum_required(VERSION 3.16)

project(Fool VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加所需的 Qt 模块
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

# 查找 MySQL 开发库
find_package(MySQL)
find_package(Qt6 COMPONENTS Sql REQUIRED)

# 添加Network模块
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Fool
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        worker.h
        worker.cpp
        newsworker.h
        newsworker.cpp
        Pray.h
        Pray.cpp
        MaxHeapManager.cpp
        MaxHeapManager.h
        dbmanagement.h
        dbmanagement.cpp
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET Fool APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(Fool SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(Fool
            ${PROJECT_SOURCES}
        )
    endif()
endif()

#如果找到 MySQL 库，链接它们（在可执行文件之后）
if(MySQL_FOUND)
    target_link_libraries(Fool PRIVATE ${MySQL_LIBRARIES})
    target_include_directories(Fool PRIVATE ${MySQL_INCLUDE_DIR})
    message(STATUS "MySQL libraries found and linked")
else()
    message(WARNING "MySQL not found - database features may not work")
endif()

target_link_libraries(Fool PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network

    Qt${QT_VERSION_MAJOR}::Sql
)



# 在 target_link_libraries 之后添加
if(WIN32 AND MySQL_FOUND)
    # 自动复制 libmysql.dll 到构建目录
    add_custom_command(TARGET Fool POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            "${MySQL_LIBRARY_DIR}/libmysql.dll"
            $<TARGET_FILE_DIR:Fool>
        COMMENT "Copying MySQL DLL to output directory"
    )

    # 调试输出路径
    message(STATUS "MySQL DLL will be copied from: ${MySQL_LIBRARY_DIR}/libmysql.dll")
    message(STATUS "Output directory: $<TARGET_FILE_DIR:Fool>")
endif()


# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.Fool)
endif()
set_target_properties(Fool PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Fool
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Fool)
endif()
