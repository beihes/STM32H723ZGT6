set(CMAKE_PROJECT_NAME "lvgl_core")

file(GLOB_RECURSE lvgl_core_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/driver/inc/*.h"
)

file(GLOB_RECURSE lvgl_core_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/driver/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/lvgl/demos/*.c"
)

set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/driver/inc/lv_conf.h" CACHE STRING "" FORCE)

# 项目自己通过 lvgl_core 编译 demo，不构建 LVGL 官方的 examples/demos/ThorVG
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)

# 直接添加 LVGL 官方子目录，它会自动创建 lvgl 目标
add_subdirectory("lvgl")

# LVGL 使用 RT-Thread 标准库时需要 RT-Thread 头文件
set(RT_THREAD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../rt-thread")
target_include_directories(lvgl SYSTEM PRIVATE
    "${RT_THREAD_DIR}/board/inc"
    "${RT_THREAD_DIR}/drivers/inc"
    "${RT_THREAD_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/devfs"
    "${RT_THREAD_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/elmfat"
    "${RT_THREAD_DIR}/rt-thread/components/dfs/dfs_v1/include"
    "${RT_THREAD_DIR}/rt-thread/components/drivers/include"
    "${RT_THREAD_DIR}/rt-thread/components/drivers/spi"
    "${RT_THREAD_DIR}/rt-thread/components/drivers/spi/sfud/inc"
    "${RT_THREAD_DIR}/rt-thread/components/libc/compilers/common/include"
    "${RT_THREAD_DIR}/rt-thread/components/libc/compilers/newlib"
    "${RT_THREAD_DIR}/rt-thread/components/libc/posix/io/epoll"
    "${RT_THREAD_DIR}/rt-thread/components/libc/posix/io/eventfd"
    "${RT_THREAD_DIR}/rt-thread/components/libc/posix/io/poll"
    "${RT_THREAD_DIR}/rt-thread/components/libc/posix/ipc"
    "${RT_THREAD_DIR}/rt-thread/components/finsh"
    "${RT_THREAD_DIR}/rt-thread/include"
    "${RT_THREAD_DIR}/rt-thread/libcpu/arm/common"
    "${RT_THREAD_DIR}/rt-thread/libcpu/arm/cortex-m7"
)
target_compile_definitions(lvgl PRIVATE _POSIX_C_SOURCE=1 SOC_FAMILY_STM32 SOC_SERIES_STM32H7 USE_HAL_DRIVER)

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
# SOC_FAMILY_STM32 SOC_SERIES_STM32H7 USE_HAL_DRIVER
# )