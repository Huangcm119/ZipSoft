cmake_minimum_required(VERSION 3.21)
project(ZipSoft VERSION 0.1.2 LANGUAGES CXX RC)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(UNICODE _UNICODE NOMINMAX _WIN32_WINNT=0x0A00 WINVER=0x0A00)

# Keep the Open dialog, drop target, default-app check and Inno Setup in sync.
set(archive_types zip 7z rar zipx tar gz tgz xz txz bz2 tbz tbz2 zst tzst cab lzh lha arj lzma)
# Other formats may normally be opened by a viewer, installer or disk tool.
set(extra_types 001 iso wim apk jar deb rpm dmg img msi cbz cbr)
set(all_types ${archive_types} ${extra_types})
list(LENGTH all_types type_count)
list(LENGTH archive_types archive_count)
string(JOIN ";*." patterns ${all_types})
string(JOIN "\", L\"." suffixes ${all_types})
file(CONFIGURE OUTPUT formats.hpp CONTENT [=[
#pragma once
namespace ui {
inline constexpr auto formats=L"*.@patterns@";
inline constexpr const wchar_t* extensions[]={L".@suffixes@"};
inline constexpr unsigned archiveCount=@archive_count@;
}
]=] @ONLY)
set(inno_types "#dim public ZipSoftExt[${type_count}]\n")
set(i 0)
foreach(ext IN LISTS all_types)
  string(APPEND inno_types "#expr ZipSoftExt[${i}] = \"${ext}\"\n")
  math(EXPR i "${i}+1")
endforeach()
file(CONFIGURE OUTPUT formats.iss CONTENT "${inno_types}" @ONLY)
if(MINGW)
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-O2> $<$<COMPILE_LANGUAGE:CXX>:-Wall> $<$<COMPILE_LANGUAGE:CXX>:-Wextra> $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-field-initializers>)
  add_link_options(-static -s -municode)
endif()
add_library(engine STATIC src/engine.cpp)
target_include_directories(engine PUBLIC src PRIVATE deps/headers/CPP)
target_link_libraries(engine PUBLIC ole32 oleaut32 uuid)
configure_file(deps/7z.dll 7z.dll COPYONLY)
add_executable(check_engine tests/engine.cpp)
target_link_libraries(check_engine PRIVATE engine)
enable_testing()
add_test(NAME archive COMMAND check_engine)
add_executable(check_associations tests/associations.cpp)
target_include_directories(check_associations PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(check_associations PRIVATE ole32 uuid shell32 shlwapi)
add_test(NAME associations COMMAND check_associations)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
  add_executable(ZipSoft WIN32 src/main.cpp src/app.rc)
  target_include_directories(ZipSoft PRIVATE assets "${CMAKE_CURRENT_BINARY_DIR}")
  if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(ZipSoft PRIVATE "-specs=${CMAKE_CURRENT_SOURCE_DIR}/src/zipsoft.specs")
  endif()
  target_link_libraries(ZipSoft PRIVATE engine comctl32 comdlg32 shlwapi shell32 gdiplus uxtheme gdi32 dwmapi)
endif()
