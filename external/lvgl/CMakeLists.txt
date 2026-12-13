set(CMAKE_PROJECT_NAME "lvgl_core")

file(GLOB_RECURSE lvgl_core_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/driver/inc/*.h"
)

file(GLOB_RECURSE lvgl_core_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/driver/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lvgl/demos/*.c"
)

set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/driver/inc/lv_conf.h" CACHE STRING "" FORCE)

# 直接添加 LVGL 官方子目录，它会自动创建 lvgl 目标
add_subdirectory("lvgl")

add_library(${CMAKE_PROJECT_NAME} OBJECT ${lvgl_core_INCLUDE} ${lvgl_core_SOURCES})

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    stm32cubemx
    rt-thread lvgl lcd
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