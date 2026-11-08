set(CMAKE_PROJECT_NAME "rt-thread")

file(GLOB_RECURSE rt_thread_CORE_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/include/*.h"
)

file(GLOB_RECURSE rt_thread_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/src/*.c"
)

# 去掉 utest 目录下的源文件
list(FILTER rt_thread_CORE_SOURCES EXCLUDE REGEX
    "/(utest)/"
)

list(FILTER rt_thread_CORE_SOURCES EXCLUDE REGEX "/rt_vsnprintf_tiny\\.c$")

# 去掉 cpu_mp 和 scheduler_mp 的源文件
list(FILTER rt_thread_CORE_SOURCES EXCLUDE REGEX
    "/(cpu_mp|scheduler_mp)\\.c$"
)

file(GLOB_RECURSE rt_thread_CPU_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/common/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/cortex-m7/*.h"
)

file(GLOB_RECURSE rt_thread_CPU_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/common/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/common/*.S"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/cortex-m7/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/cortex-m7/context_gcc.S"
)

list(FILTER rt_thread_CPU_SOURCES EXCLUDE REGEX
    "/(divsi3\\.S|mpu\\.c)$"
)

file(GLOB_RECURSE rt_thread_DFS_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/devfs"
	"${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/elmfat"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/include"
)

file(GLOB_RECURSE rt_thread_DFS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/devfs/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/elmfat/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/src/*.c"
)

file(GLOB_RECURSE rt_thread_DRIVERS_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/sfud/inc/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_spi_flash_sfud.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_spi_flash.h"
)

file(GLOB_RECURSE rt_thread_DRIVERS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/core/device.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/completion_comm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/completion_up.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/condvar.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/dataqueue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/pipe.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/ringblk_buf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/ringbuffer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/waitqueue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/workqueue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/ipc/workqueue.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/pin/dev_pin.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/serial/dev_serial.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/sfud/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_qspi_core.c"
    # "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_spi_bus.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_spi_core.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_spi_flash_sfud.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/dev_spi.c"
)

file(GLOB_RECURSE rt_thread_FINSH_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/finsh/*.h"
)

file(GLOB_RECURSE rt_thread_FINSH_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/finsh/*.c"
)

file(GLOB_RECURSE rt_thread_LIBC_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/compilers/common/include/*.h"
)

file(GLOB_RECURSE rt_thread_LIBC_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/compilers/common/ctime.c"
)

file(GLOB_RECURSE rt_thread_BOARD_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/board/inc/*.h"
)

file(GLOB_RECURSE rt_thread_BOARD_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/board/src/*.c"
)

file(GLOB_RECURSE rt_thread_BSP_DRIVERS_INCLUDE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/inc/*.h"
)

file(GLOB_RECURSE rt_thread_BSP_DRIVERS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/src/*.c"
)

add_library (${CMAKE_PROJECT_NAME} OBJECT ${rt_thread_CORE_INCLUDE} ${rt_thread_CORE_SOURCES}
    ${rt_thread_CPU_INCLUDE} ${rt_thread_CPU_SOURCES}
    ${rt_thread_DFS_INCLUDE} ${rt_thread_DFS_SOURCES}
    ${rt_thread_DRIVERS_INCLUDE} ${rt_thread_DRIVERS_SOURCES}
    ${rt_thread_FINSH_INCLUDE} ${rt_thread_FINSH_SOURCES}
    ${rt_thread_LIBC_INCLUDE} ${rt_thread_LIBC_SOURCES}
    ${rt_thread_BOARD_INCLUDE} ${rt_thread_BOARD_SOURCES}
    ${rt_thread_BSP_DRIVERS_INCLUDE} ${rt_thread_BSP_DRIVERS_SOURCES}
)

target_include_directories(${CMAKE_PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/board/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/devfs
	${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/filesystems/elmfat
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/dfs/dfs_v1/include
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/include
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/drivers/spi/sfud/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/compilers/common/include
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/compilers/newlib
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/posix/io/epoll
	${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/posix/io/eventfd
	${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/posix/io/poll
	${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/libc/posix/ipc
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/drivers/phy
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/drivers/smp_call
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/components/finsh
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/libc/compilers/common/include
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/libc/compilers/newlib
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/libc/posix/io/epoll
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/libc/posix/io/poll
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/libc/posix/ipc
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/at/at_socket
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/at/include
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/netdev/include
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/sal/impl
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/sal/include
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/sal/include/socket
    # ${CMAKE_CURRENT_SOURCE_DIR}/components/net/sal/include/socket/sys_socket
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/include
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/common
    ${CMAKE_CURRENT_SOURCE_DIR}/rt-thread/libcpu/arm/cortex-m7
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    stm32cubemx
)

# 在调试构建中定义 _DEBUG 宏
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>:_DEBUG>
    )
endif()

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    SOC_FAMILY_STM32 SOC_SERIES_STM32H7 USE_HAL_DRIVER 
)