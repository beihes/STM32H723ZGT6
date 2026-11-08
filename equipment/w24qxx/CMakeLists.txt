set(CMAKE_PROJECT_NAME "w25qxx")

file(GLOB_RECURSE w25qxx_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/inc/*.h"
)

file(GLOB_RECURSE w25qxx_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

add_library (${CMAKE_PROJECT_NAME} OBJECT ${w25qxx_INCLUDE} ${w25qxx_SOURCES})

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    stm32cubemx
    rt-thread
)

# 在调试构建中定义 _DEBUG 宏
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>:_DEBUG>
    )
endif()

# target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
#         SOC_FAMILY_STM32 SOC_SERIES_STM32H7 USE_HAL_DRIVER
# )