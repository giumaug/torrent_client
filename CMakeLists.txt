#https://stackoverflow.com/questions/13703647/how-to-properly-add-include-directories-with-cmake
#https://stackoverflow.com/questions/72926801/cmake-target-include-directories-do-i-use-public-private-or-interface

#TO BUILD:
#cmake -Bbuild -DCMAKE_BUILD_TYPE=Release
#cmake --build build

cmake_minimum_required(VERSION 4.0)
  
project(TorrentClient LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)

find_package(PkgConfig REQUIRED)

pkg_check_modules(OPENSSL openssl REQUIRED)


add_subdirectory(src)






