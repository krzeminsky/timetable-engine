add_executable(timetable_tests
	time_test.cpp
	model/model_test.cpp
	model/slots_test.cpp
	model/variables_test.cpp
	model/model_fixture.cpp
)

target_link_libraries(timetable_tests PRIVATE
	${PROJECT_NAME}_lib
	GTest::gtest_main
)

gtest_discover_tests(timetable_tests)