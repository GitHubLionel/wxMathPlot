# IMPORTANT: Define your wxWidgets PATH on line 23

# IMPORTANT: with MinGW compiler, you have two environments available : UCRT or MSVCRT runtine.
# You may need to adapt the path to the right compiler.

# if necessary, force CMake to use your original MinGW compiler
if(WIN32 AND MINGW)
set(MINGW_ROOT_DIR "D:/Programmation_2025/mingw64")
set(CMAKE_C_COMPILER "${MINGW_ROOT_DIR}/bin/gcc.exe" CACHE FILEPATH "C compiler" FORCE)
set(CMAKE_CXX_COMPILER "${MINGW_ROOT_DIR}/bin/c++.exe" CACHE FILEPATH "C++ compiler" FORCE)
endif()

include (CMakePrintHelpers)
cmake_minimum_required(VERSION 3.25)

# C++ Standard alignment
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Automatic 'd' suffix for libraries generated in Debug mode
set(CMAKE_DEBUG_POSTFIX d)

# wxWidgets PATH
set(wxWidgets_ROOT_DIR "C:/wxWidgetsDev/wx-3.2.6")
set(wxWidgets_LIB_DIR "${wxWidgets_ROOT_DIR}/lib/vc14x_x64_dll") 

# Select configuration suffix BEFORE calling find_package
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(wxWidgets_CONFIGURATION mswud) # Unicode + Debug
else()
    set(wxWidgets_CONFIGURATION mswu)  # Unicode + Release
endif()

# Search required package
find_package(wxWidgets REQUIRED core base adv aui)

if (CMAKE_VERSION VERSION_GREATER_EQUAL "4.2")
  include (UsewxWidgets)
else()
    include(${wxWidgets_USE_FILE})
endif()

set(WX_RC_FILE "${wxWidgets_INCLUDE_DIRS}/wx/msw/wx.rc")

project(wxMathPlot)
set(LIB_VERSION_MAJOR "2")
set(LIB_VERSION_MINOR "1")
set(LIB_VERSION_PATCH "0")

# PREPROCESSOR MACROS
add_compile_definitions(
    __GNUWIN64__
    __WXMSW__
    _UNICODE
    UNICODE
    wxUSE_UNICODE=1
    NOPCH
    WXUSINGDLL
)

# Dynamic Debug/Release macros
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(_DEBUG __WXDEBUG__)
else()
    add_compile_definitions(NDEBUG)
endif()

if (MSVC)
	add_compile_options(/W4)
else()
	add_compile_options(-Wall -Wextra)
endif()

# Default build type configuration
# IMPORTANT: when you change the build type in the GUI, you MUST click "Configure" after
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "Setting build type to 'Debug' as none was specified.")
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Choose the type of build." FORCE)
endif()
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release")

if (CMAKE_TOOLCHAIN_FILE)
	find_package(WebP CONFIG REQUIRED)
endif()

# wxMathPlot lib
set(wxmathplot_src mathplot/mathplot.cpp MathPlotConfig/MathPlotConfig.cpp)
add_library(wxmathplot SHARED ${wxmathplot_src})
target_link_libraries(wxmathplot PRIVATE ${wxWidgets_LIBRARIES} )

add_library(wxmathplot_static ${wxmathplot_src})
target_link_libraries(wxmathplot_static PRIVATE ${wxWidgets_LIBRARIES} )

target_include_directories(wxmathplot PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/mathplot
		${CMAKE_CURRENT_SOURCE_DIR}/MathPlotConfig)
target_include_directories(wxmathplot_static PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/mathplot
		${CMAKE_CURRENT_SOURCE_DIR}/MathPlotConfig)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/MathPlotConfig)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/mathplot)

install(TARGETS wxmathplot wxmathplot_static
	RUNTIME DESTINATION bin COMPONENT Applications
	LIBRARY DESTINATION lib COMPONENT Libraries
)
install(FILES mathplot/mathplot.h DESTINATION include/wxmathplot COMPONENT Development)
install(FILES MathPlotConfig/MathPlotConfig.h DESTINATION include/wxmathplot COMPONENT Development)

# Demos
add_executable(MathPlotDemo 
	MathPlotDemo/MathPlotDemoApp.cpp MathPlotDemo/MathPlotDemoMain.cpp
	MathPlotDemo/resource.rc
	)
target_link_libraries(MathPlotDemo PRIVATE wxmathplot_static ${wxWidgets_LIBRARIES}  )
if (CMAKE_TOOLCHAIN_FILE)
	target_link_libraries(MathPlotDemo PRIVATE WebP::webp WebP::webpdecoder WebP::webpdemux )
endif()

add_executable(MathPlotConfigDemo 
	MathPlotConfig/MathPlotConfigDemo.cpp
	MathPlotConfig/resource.rc
	)
target_link_libraries(MathPlotConfigDemo PRIVATE ${wxWidgets_LIBRARIES} wxmathplot_static )
if (CMAKE_TOOLCHAIN_FILE)
	target_link_libraries(MathPlotConfigDemo PRIVATE WebP::webp WebP::webpdecoder WebP::webpdemux )
endif()

if(WIN32 AND MSVC)
	set_target_properties(MathPlotDemo PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS")
	set_target_properties(MathPlotConfigDemo PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS")
endif()

if(WIN32 AND MINGW)
  target_link_options(MathPlotDemo PRIVATE "-mwindows")
  target_link_options(MathPlotConfigDemo PRIVATE "-mwindows")
endif()

set(MY_PATH "PATH=%PATH%;${wxWidgets_LIB_DIR}")
set_target_properties(MathPlotDemo PROPERTIES VS_DEBUGGER_ENVIRONMENT "${MY_PATH}")
set_target_properties(MathPlotConfigDemo PROPERTIES VS_DEBUGGER_ENVIRONMENT "${MY_PATH}")

#CPack

set(CPACK_PACKAGE_DESCRIPTION "wxMathPlot")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "wxMathPlot")
set(CPACK_PACKAGE_VENDOR "wxMathPlot")
set(CPACK_PACKAGE_CONTACT "https://github.com/GitHubLionel/wxMathPlot")
set(CPACK_PACKAGE_VERSION_MAJOR "${LIB_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${LIB_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${LIB_VERSION_PATCH}")
set(CPACK_PACKAGE_FILE_NAME "${CMAKE_PROJECT_NAME}_${LIB_VERSION_MAJOR}.${LIB_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}_${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_SOURCE_PACKAGE_FILE_NAME "${CMAKE_PROJECT_NAME}_${LIB_VERSION_MAJOR}.${LIB_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}")

set(CPACK_COMPONENTS_ALL Libraries Development Applications)
include(CPack)
cmake_print_variables(wxWidgets_LIBRARIES)
cmake_print_properties(TARGETS wxmathplot wxmathplot_static wxWidgets::wxWidgets
		PROPERTIES INTERFACE_INCLUDE_DIRECTORIES
		           INTERFACE_LINK_LIBRARIES)

