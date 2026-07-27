cmake_minimum_required(VERSION 3.11)

project(game_server CXX)
set(CMAKE_CXX_STANDARD 20)

if (MSVC)
    add_compile_definitions(_WIN32_WINNT=0x0601)
    set(CMAKE_CXX_FLAGS_RELEASE "/MT")
    set(CMAKE_CXX_FLAGS_DEBUG "/MD")
endif()

include(${CMAKE_BINARY_DIR}/conanbuildinfo_multi.cmake)
conan_basic_setup(TARGETS)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)


add_library(game_model STATIC
	src/model_serialization.cpp
	src/model.cpp
	src/loot_generator.cpp
    src/trophei.cpp
    src/collision_detector.cpp
)

target_link_libraries(game_model PUBLIC CONAN_PKG::boost Threads::Threads)

add_library(posgre_model STATIC
	src/service_pstgre.cpp
	src/service_pstgre.h
	src/player_pstgre.cpp
	src/player_pstgre.h
	src/use_cases.cpp
	src/use_cases.h
	src/postgre.cpp
	src/postgre.h
	src/connection_pool.cpp
	src/connection_pool.h
	src/util/tagged_pstgree.h
	src/util/tagged_uuid.cpp
	src/util/tagged_uuid.h)


target_link_libraries(posgre_model PUBLIC CONAN_PKG::boost Threads::Threads CONAN_PKG::libpq CONAN_PKG::libpqxx)

add_executable(game_server_tests
	tests/state-serialization-tests.cpp
)

target_link_libraries(game_server_tests CONAN_PKG::catch2 game_model)

add_executable(game_server
    src/main.cpp
    src/http_server.cpp
    src/http_server.h
    src/sdk.h
    src/tagged.h
    src/ticker.h
    src/json_loader.h
    src/json_loader.cpp
    src/request_handler.cpp
    src/request_handler.h
)


target_compile_definitions(game_server PRIVATE
    BOOST_BEAST_USE_STD_STRING_VIEW)

target_link_libraries(game_server
    PRIVATE
    game_model
    posgre_model
    CONAN_PKG::boost
)

target_include_directories(game_server PRIVATE
    ${CONAN_INCLUDE_DIRS_BOOST}
)

