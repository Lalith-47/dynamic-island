find_package(Qt6 6.5 QUIET COMPONENTS Test)

if(Qt6Test_FOUND)
    add_executable(test_core
        test_core.cpp
        ${CMAKE_SOURCE_DIR}/src/kwinfocushelper.cpp
        ${CMAKE_SOURCE_DIR}/src/kwinfocushelper.h
    )
    target_include_directories(test_core PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(test_core PRIVATE
        Qt6::Core
        Qt6::DBus
        Qt6::Test
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test_core PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_core COMMAND test_core)
    set_tests_properties(test_core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_motion
        test_motion.cpp
        ${CMAKE_SOURCE_DIR}/src/springengine.cpp
        ${CMAKE_SOURCE_DIR}/src/springengine.h
    )
    target_include_directories(test_motion PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(test_motion PRIVATE
        Qt6::Core
        Qt6::Test
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test_motion PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_motion COMMAND test_motion)
    set_tests_properties(test_motion PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(test_golden
        test_golden.cpp
        ${CMAKE_SOURCE_DIR}/src/sourcespring.cpp
        ${CMAKE_SOURCE_DIR}/src/sourcespring.h
    )
    target_include_directories(test_golden PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_compile_definitions(test_golden PRIVATE GOLDEN_DIR="${CMAKE_SOURCE_DIR}/golden")
    target_link_libraries(test_golden PRIVATE
        Qt6::Core
        Qt6::Test
    )
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test_golden PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_golden COMMAND test_golden)
    set_tests_properties(test_golden PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
else()
    message(STATUS "Qt6::Test not found; skipping test_core")
endif()

find_program(QMLTESTRUNNER_EXECUTABLE
    NAMES qmltestrunner6 qmltestrunner
    PATHS /usr/lib/qt6/bin /usr/lib64/qt6/bin
    NO_DEFAULT_PATH
)
if(NOT QMLTESTRUNNER_EXECUTABLE)
    find_program(QMLTESTRUNNER_EXECUTABLE NAMES qmltestrunner6 qmltestrunner)
endif()

if(QMLTESTRUNNER_EXECUTABLE)
    set(THEME_TEST_IMPORT_DIR "${CMAKE_CURRENT_BINARY_DIR}/qml_imports")
    file(MAKE_DIRECTORY "${THEME_TEST_IMPORT_DIR}/DynamicIslandTheme")
    file(WRITE "${THEME_TEST_IMPORT_DIR}/DynamicIslandTheme/qmldir"
        "module DynamicIslandTheme\nsingleton Theme 1.0 Theme.qml\n"
    )
    configure_file(
        "${CMAKE_SOURCE_DIR}/qml/Theme.qml"
        "${THEME_TEST_IMPORT_DIR}/DynamicIslandTheme/Theme.qml"
        COPYONLY
    )

    add_test(NAME tst_theme
        COMMAND "${QMLTESTRUNNER_EXECUTABLE}"
            -platform offscreen
            -import "${THEME_TEST_IMPORT_DIR}"
            -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_theme.qml"
    )
    set_tests_properties(tst_theme PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_test(NAME tst_menu
        COMMAND "${QMLTESTRUNNER_EXECUTABLE}"
            -platform offscreen
            -import "${CMAKE_SOURCE_DIR}/qml"
            -input "${CMAKE_CURRENT_SOURCE_DIR}/tst_menu.qml"
    )
    set_tests_properties(tst_menu PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
else()
    message(STATUS "qmltestrunner not found; skipping tst_theme")
endif()
