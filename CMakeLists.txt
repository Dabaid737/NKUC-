cmake_minimum_required(VERSION 3.16)

project(worksimulator VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 原来这里只找了 Widgets
# 现在需要同时找 Widgets 和 Network
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(worksimulator
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        resource.qrc

        pvzwindow.cpp
        pvzwindow.h

        gameview.h
        gameview.cpp

        qqwindow.h
        qqwindow.cpp
    )

else()
    if(ANDROID)
        add_library(worksimulator SHARED
            ${PROJECT_SOURCES}
            resource.qrc

            pvzwindow.cpp
            pvzwindow.h

            gameview.h
            gameview.cpp

            qqwindow.h
            qqwindow.cpp
        )
    else()
        add_executable(worksimulator
            ${PROJECT_SOURCES}
            resource.qrc

            pvzwindow.cpp
            pvzwindow.h

            gameview.h
            gameview.cpp

            qqwindow.h
            qqwindow.cpp
        )
    endif()
endif()

# 原来这里只链接了 Widgets
# 现在需要同时链接 Widgets 和 Network
target_link_libraries(worksimulator PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.worksimulator)
endif()

set_target_properties(worksimulator PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)

install(TARGETS worksimulator
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(worksimulator)
endif()