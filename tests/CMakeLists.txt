add_executable(protocol_test protocol_test.cpp)
target_link_libraries(protocol_test PRIVATE seriouspuck_core)
target_compile_options(protocol_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME protocol COMMAND protocol_test)

add_executable(mapper_test mapper_test.cpp)
target_link_libraries(mapper_test PRIVATE seriouspuck_core)
target_compile_options(mapper_test PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME mapper COMMAND mapper_test)
