find_package(OpenSSL REQUIRED)

add_subdirectory( ${CMAKE_SOURCE_DIR}/src/torrent/ )

add_executable(${CMAKE_PROJECT_NAME} ${CMAKE_PROJECT_NAME}.cpp)

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/inc/ )

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Torrent OpenSSL::Crypto)


#https://www.f-ax.de/dev/2020/10/07/cmake-config-package.html ????
#https://stackoverflow.com/questions/54545465/how-to-use-cmake-to-check-if-some-libraries-exists-before-build-our-sources/54548499

