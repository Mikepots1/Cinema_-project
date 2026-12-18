cmake_minimum_required(VERSION 3.16)
project(CinemaSolnechny LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "CinemaSolnechny is built for Windows only.")
endif()

add_executable(cinema
    src/main.cpp
    src/movies.cpp
    src/cinema.cpp
    src/bookings.cpp
    src/utils.cpp
    src/pages.cpp
    src/routes.cpp
    src/server.cpp
)

target_compile_features(cinema PRIVATE cxx_std_17)

find_package(Threads REQUIRED)
target_link_libraries(cinema PRIVATE Threads::Threads ws2_32 shell32)

if(MSVC)
    target_compile_options(cinema PRIVATE /utf-8)
endif()

# Копируем файлы сайта рядом с .exe, включая сборки в папках Debug / Release.
foreach(folder templates static assets)
    add_custom_command(TARGET cinema POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/${folder}"
            "$<TARGET_FILE_DIR:cinema>/${folder}"
    )
endforeach()
