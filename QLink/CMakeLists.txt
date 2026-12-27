cmake_minimum_required(VERSION 3.16)

project(Qlink VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找Qt组件（包含Test模块）
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Test)

# 主程序源文件
set(MAIN_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        block.h
        block.cpp
        image.qrc
        player.h player.cpp
        buff.h buff.cpp
)

# 测试程序源文件
set(TEST_SOURCES
        simpletest.h
        simpletest.cpp
        # 测试需要依赖的源文件
        mainwindow.h mainwindow.cpp
        block.h block.cpp
        player.h player.cpp
        buff.h buff.cpp
)

# 构建主程序
if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Qlink
        MANUAL_FINALIZATION
        ${MAIN_SOURCES}
    )
else()
    if(ANDROID)
        add_library(Qlink SHARED
            ${MAIN_SOURCES}
        )
    else()
        add_executable(Qlink
            ${MAIN_SOURCES}
        )
    endif()
endif()

target_link_libraries(Qlink PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# 构建测试程序（单独的可执行文件）
add_executable(QlinkTest
    ${TEST_SOURCES}
)

# 测试程序需要链接Test模块
target_link_libraries(QlinkTest PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Test
)

# 主程序的其他配置（保持不变）
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.Qlink)
endif()
set_target_properties(Qlink PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Qlink
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Qlink)
endif()
