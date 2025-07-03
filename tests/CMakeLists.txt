# Collect test sources
file(GLOB TEST_SOURCES *.cpp)

# Define test binary name
set(BINARY ${LOCAL_PROJECT_NAME}_tst)

# Create test executable
add_executable(${BINARY} ${TEST_SOURCES})

# Set output directory for the test binary
set_target_properties(${BINARY} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Link required libraries
target_link_libraries(${BINARY} PUBLIC
    ${LOCAL_PROJECT_NAME}_lib
    gtest
)

# Register the test with CTest
add_test(NAME ${BINARY} COMMAND $<TARGET_FILE:${BINARY}>)

# Print collected test sources
message(STATUS "TEST_SOURCES: ${TEST_SOURCES}")