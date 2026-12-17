cmake_minimum_required(VERSION 3.16)

set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "Qt 5.14.2 is x86_64-only" FORCE)
project(phonebook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# --- Ядро без Qt -------------------------------------------------------------
add_library(phonebook_core STATIC
    src/core/Date.cpp
    src/core/Contact.cpp
    src/core/Utf8.cpp
    src/core/Validation.cpp
    src/core/FileContactStorage.cpp
    src/core/ContactBook.cpp
)
target_include_directories(phonebook_core PUBLIC src/core)

# --- Консольное приложение (задача 1) ----------------------------------------
add_executable(phonebook_cli src/cli/main.cpp)
target_link_libraries(phonebook_cli PRIVATE phonebook_core)

# --- Графическое приложение на Qt (задача 2) ------------------------------------
# Выбор хранилища по умолчанию определяется при сборке:
#   cmake -DPHONEBOOK_DEFAULT_STORAGE=postgres ...
# Его можно переопределить файлом config.ini или аргументом --storage=file|postgres.
set(PHONEBOOK_DEFAULT_STORAGE "file" CACHE STRING "Хранилище по умолчанию: file или postgres")
set_property(CACHE PHONEBOOK_DEFAULT_STORAGE PROPERTY STRINGS file postgres)
option(PHONEBOOK_BUILD_GUI "Собирать приложение на Qt, если Qt найден" ON)

if(PHONEBOOK_BUILD_GUI)
    find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Sql QUIET)
    if(QT_FOUND)
        find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)
        set(CMAKE_AUTOMOC ON)

        add_library(phonebook_gui_lib STATIC
            src/gui/AppConfig.cpp
            src/gui/PostgresContactStorage.cpp
            src/gui/StorageFactory.cpp
            src/gui/ContactTableModel.cpp
            src/gui/ContactFilterProxy.cpp
            src/gui/ContactDialog.cpp
            src/gui/MainWindow.cpp
        )
        target_include_directories(phonebook_gui_lib PUBLIC src/gui)
        target_compile_definitions(phonebook_gui_lib PRIVATE PHONEBOOK_DEFAULT_STORAGE="${PHONEBOOK_DEFAULT_STORAGE}")
        target_link_libraries(phonebook_gui_lib PUBLIC phonebook_core Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)

        add_executable(phonebook_gui src/gui/main.cpp)
        target_link_libraries(phonebook_gui PRIVATE phonebook_gui_lib)

        add_executable(phonebook_gui_tests tests/test_gui.cpp)
        target_link_libraries(phonebook_gui_tests PRIVATE phonebook_gui_lib)

        configure_file(config.example.ini ${CMAKE_BINARY_DIR}/config.example.ini COPYONLY)
        message(STATUS "Qt${QT_VERSION_MAJOR} найден: собираем phonebook_gui (хранилище по умолчанию: ${PHONEBOOK_DEFAULT_STORAGE})")
    else()
        message(STATUS "Qt не найден: phonebook_gui пропущен (консольная версия и тесты собираются)")
    endif()
endif()

# --- Тесты -------------------------------------------------------------------
enable_testing()
add_executable(phonebook_tests tests/test_main.cpp)
target_link_libraries(phonebook_tests PRIVATE phonebook_core)
add_test(NAME core COMMAND phonebook_tests)
if(TARGET phonebook_gui_tests)
    add_test(NAME gui COMMAND phonebook_gui_tests)
    set_tests_properties(gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
