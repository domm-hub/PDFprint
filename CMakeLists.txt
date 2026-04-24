cmake_minimum_required(VERSION 3.16)
project(VibePrintStudio)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport Pdf)

add_executable(VibePrintStudio MACOSX_BUNDLE main.cpp VibePrinter.cpp VibePrinter.h)
target_link_libraries(VibePrintStudio PRIVATE Qt6::Widgets Qt6::PrintSupport Qt6::Pdf)

if(APPLE)
    set_target_properties(VibePrintStudio PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.vibeprint.studio"
        MACOSX_BUNDLE_BUNDLE_NAME "VibePrint Studio"
        MACOSX_BUNDLE_BUNDLE_VERSION "1.0.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
    )
endif()