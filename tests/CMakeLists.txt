add_executable(timetable_tests
	engine_test.cpp
	model/builder_test.cpp
	model/constraints_test.cpp
	model/variables_test.cpp
)

target_link_libraries(timetable_tests PRIVATE
	${PROJECT_NAME}_lib
	GTest::gtest_main
)

gtest_discover_tests(timetable_tests)