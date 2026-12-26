add_executable(cfminimal_tests
    cfminimal_tests.cpp
)

target_link_libraries(cfminimal_tests PRIVATE cfminimal::cfminimal)

if(MSVC)
    target_compile_options(cfminimal_tests PRIVATE
        /W3
        /permissive-
        /utf-8
    )
endif()

add_test(NAME cfminimal_api_tests COMMAND cfminimal_tests)
