cmake_minimum_required(VERSION 3.14)
project(dungeon_editor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- 1. Подключаем GoogleTest ---
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/heads/main.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- 2. Создаем библиотеку (Logic) ---
# Указываем и cpp (src), и hpp (include)
add_library(npc_lib 
    src/npc.cpp 
    include/npc.h
)

# ГЛАВНОЕ ИЗМЕНЕНИЕ:
# Говорим, что header-файлы лежат в папке include.
# PUBLIC означает: "Я использую эту папку, и все, кто меня подключат, тоже будут её видеть".
target_include_directories(npc_lib PUBLIC include)

# --- 3. Основная программа (Game) ---
add_executable(lab_game src/main.cpp)
target_link_libraries(lab_game PRIVATE npc_lib)

# --- 4. Тесты (Tests) ---
enable_testing()

add_executable(run_tests tests/test_runner.cpp)
target_link_libraries(run_tests PRIVATE npc_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(run_tests)