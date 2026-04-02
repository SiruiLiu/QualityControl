
cmake_minimum_required (VERSION 3.8)

project ("ReadOutParameter")
message(STATUS "Can't detect runtime and/or arch")
# set中后面的值无需引号，并且中间无，隔开
SET(USER_KEY Hello World)

message(STATUS "result:${USER_KEY}")
set(CMAKE_CXX_STANDARD 17)
# 配置OpenMP
FIND_PACKAGE( OpenMP REQUIRED)
if(OPENMP_FOUND)
message("OPENMP FOUND")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


endif()


# 配置三方库搜索路径
include_directories(
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/opencv/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/7zip/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/depends/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/spdlog/include"
)

link_directories(
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/opencv/lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/7zip/lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/depends/lib"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/spdlog/lib"
)


#LINK_DIRECTORIES("D:/SoftWare/bzip2_cmake-master/bzip2_cmake-master/build/Release")#指定该dll的lib所在路径

# add_compile_definitions(_HAS_STD_BYTE=0)
# add_compile_options(/Od)


message(STATUS "result:${SRC_LIST}")
message(STATUS "CMAKE_PROGRAM_PATH:${PROJECT_SOURCE_DIR}")

# 遍历获取source/路径下所有的*.h文件列表
file(GLOB_RECURSE SRC_DIR_H "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# 遍历获取source/路径下所有的*.hpp文件列表
file(GLOB_RECURSE SRC_DIR_HPP "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp")
# 遍历获取source/路径下所有的*.cpp文件列表
file(GLOB_RECURSE ALL_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
# 删除构建输出和生成目录中的杂项源码
file(GLOB_RECURSE OUTALL_SRCS
    "${CMAKE_CURRENT_SOURCE_DIR}/out/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/build/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/build_nmake_test/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/build_vs_test/*.cpp"
)

list(REMOVE_ITEM ALL_SRCS ${OUTALL_SRCS})


# 打印消息
message(STATUS "SRC_DIR_LIST:${SRC_DIR_H}")

add_definitions(-D_CRT_SECURE_NO_WARNINGS)

# 将源代码添加到此项目的可执行文件。
add_executable(ReadOutParameter ${ALL_SRCS})

# 获取目标的链接标志属性
get_target_property(EXISTING_LINK_FLAGS ReadOutParameter LINK_FLAGS)
message(EXISTING_LINK_FLAGS)

if(EXISTING_LINK_FLAGS STREQUAL "EXISTING_LINK_FLAGS-NOTFOUND")
    set(EXISTING_LINK_FLAGS "")
endif()

# 添加强制引用符号的链接器标志
set_target_properties(ReadOutParameter PROPERTIES
    LINK_FLAGS "/INCLUDE:__tcmalloc"
)

target_compile_options(ReadOutParameter PRIVATE /W0)
# 指定链接库，Debug/Release 分别链接对应版本的 OpenCV
target_link_libraries(ReadOutParameter
    PRIVATE
        debug opencv_world412d
        optimized opencv_world412
        bit7z
        zlibwapi
        libtcmalloc_minimal
)
#TARGET_LINK_LIBRARIES(ReadOutParameter opencv_world412 bit7z zlibwapi)
