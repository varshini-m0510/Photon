include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(test_matching_engine test_matching_engine.cpp ../src/order_book.cpp ../src/matching_engine.cpp)
add_test(NAME test_matching_engine COMMAND test_matching_engine)
