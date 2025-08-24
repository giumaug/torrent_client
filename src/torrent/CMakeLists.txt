#find_package(PkgConfig REQUIRED)
#pkg_check_modules(OPENSSL openssl REQUIRED)

add_library(Torrent STATIC)

target_sources(Torrent
  PRIVATE
    ${CMAKE_SOURCE_DIR}/src/torrent/TrackerProtocol.cpp
    ${CMAKE_SOURCE_DIR}/src/torrent/Torrent.cpp
  PUBLIC
    ${CMAKE_SOURCE_DIR}/inc/torrent/Torrent.hpp
  )

target_include_directories(Torrent PUBLIC ${CMAKE_SOURCE_DIR}/inc/ )
  
#https://stackoverflow.com/questions/73627065/how-to-link-openssl-in-cmake-propely


