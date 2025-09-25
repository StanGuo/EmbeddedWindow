cmake_minimum_required(VERSION 3.16)

project(EmbeddedWidgetTest VERSION 1.0.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找Qt组件（自动检测版本）
find_package(Qt6 QUIET COMPONENTS Core Widgets Gui)
if(NOT Qt6_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS Core Widgets Gui)
    set(QT_VERSION_MAJOR 5)
else()
    set(QT_VERSION_MAJOR 6)
endif()

# 启用Qt的MOC、UIC、RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 设置源文件
set(SOURCES
    main.cpp
    EmbeddedWidget.cpp
    EmbeddedWidgetUtils.cpp
)

# 设置头文件
set(HEADERS
    EmbeddedWidget.h
    EmbeddedWidgetUtils.h
)

# 创建可执行文件
add_executable(EmbeddedWidgetTest ${SOURCES} ${HEADERS})

# 链接Qt库（根据检测到的版本）
if(QT_VERSION_MAJOR EQUAL 6)
    target_link_libraries(EmbeddedWidgetTest
        Qt6::Core
        Qt6::Widgets
        Qt6::Gui
    )
else()
    target_link_libraries(EmbeddedWidgetTest
        Qt5::Core
        Qt5::Widgets
        Qt5::Gui
    )
endif()

# Windows特定设置
if(WIN32)
    # 设置Windows子系统
    set_target_properties(EmbeddedWidgetTest PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    
    # 链接Windows API库
    target_link_libraries(EmbeddedWidgetTest
        user32
        psapi
        shell32
        ole32
    )
    
    # 添加Windows特定的编译定义
    target_compile_definitions(EmbeddedWidgetTest PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
    
    # Qt版本特定的Windows设置
    if(QT_VERSION_MAJOR EQUAL 6)
        # Qt6 Windows特定设置
        get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    else()
        # Qt5 Windows特定设置
        get_target_property(QT_QMAKE_EXECUTABLE Qt5::qmake IMPORTED_LOCATION)
    endif()
endif()

# Linux特定设置
if(UNIX AND NOT APPLE)
    # 链接X11库（用于窗口嵌入）
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(X11 REQUIRED x11)
    target_link_libraries(EmbeddedWidgetTest ${X11_LIBRARIES})
    target_include_directories(EmbeddedWidgetTest PRIVATE ${X11_INCLUDE_DIRS})
    target_compile_definitions(EmbeddedWidgetTest PRIVATE ${X11_CFLAGS_OTHER})
endif()

# macOS特定设置
if(APPLE)
    # 链接macOS框架
    find_library(COREFOUNDATION_LIBRARY CoreFoundation)
    find_library(APPLICATIONSERVICES_LIBRARY ApplicationServices)
    find_library(OBJC_LIBRARY objc)
    
    target_link_libraries(EmbeddedWidgetTest
        ${COREFOUNDATION_LIBRARY}
        ${APPLICATIONSERVICES_LIBRARY}
        ${OBJC_LIBRARY}
    )
endif()

# 设置输出目录
set_target_properties(EmbeddedWidgetTest PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 复制Qt DLL到输出目录（Windows）
if(WIN32)
    # 根据Qt版本获取windeployqt路径
    if(QT_VERSION_MAJOR EQUAL 6)
        get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    else()
        get_target_property(QT_QMAKE_EXECUTABLE Qt5::qmake IMPORTED_LOCATION)
    endif()
    
    get_filename_component(QT_WINDEPLOYQT_EXECUTABLE ${QT_QMAKE_EXECUTABLE} DIRECTORY)
    set(QT_WINDEPLOYQT_EXECUTABLE "${QT_WINDEPLOYQT_EXECUTABLE}/windeployqt.exe")
    
    # 添加自定义目标来部署Qt库
    add_custom_target(DeployQt
        COMMAND ${CMAKE_COMMAND} -E echo "Deploying Qt libraries..."
        COMMAND ${QT_WINDEPLOYQT_EXECUTABLE} --dir ${CMAKE_BINARY_DIR}/bin ${CMAKE_BINARY_DIR}/bin/EmbeddedWidgetTest.exe
        DEPENDS EmbeddedWidgetTest
        COMMENT "Deploying Qt libraries to output directory"
    )
endif()

# 设置编译选项
if(MSVC)
    target_compile_options(EmbeddedWidgetTest PRIVATE
        /W3
        /utf-8
        /permissive-
    )
else()
    target_compile_options(EmbeddedWidgetTest PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# 设置调试信息
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(EmbeddedWidgetTest PRIVATE
        QT_DEBUG
        DEBUG
    )
else()
    target_compile_definitions(EmbeddedWidgetTest PRIVATE
        QT_NO_DEBUG
        NDEBUG
    )
endif()

# 打印配置信息
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
if(QT_VERSION_MAJOR EQUAL 6)
    message(STATUS "Qt version: ${Qt6_VERSION}")
else()
    message(STATUS "Qt version: ${Qt5_VERSION}")
endif()
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")

# 安装规则
install(TARGETS EmbeddedWidgetTest
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# 创建运行脚本（可选）
if(WIN32)
    file(WRITE ${CMAKE_BINARY_DIR}/run_test.bat
        "@echo off\n"
        "cd /d ${CMAKE_BINARY_DIR}/bin\n"
        "EmbeddedWidgetTest.exe\n"
        "pause\n"
    )
    message(STATUS "Created run_test.bat in build directory")
endif()

if(UNIX)
    file(WRITE ${CMAKE_BINARY_DIR}/run_test.sh
        "#!/bin/bash\n"
        "cd ${CMAKE_BINARY_DIR}/bin\n"
        "./EmbeddedWidgetTest\n"
    )
    execute_process(COMMAND chmod +x ${CMAKE_BINARY_DIR}/run_test.sh)
    message(STATUS "Created run_test.sh in build directory")
endif()