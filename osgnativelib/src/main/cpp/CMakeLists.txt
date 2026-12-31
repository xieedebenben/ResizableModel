cmake_minimum_required(VERSION 3.18.1)

project("osgnativelib")

find_library(log-lib log)

# 项目内只提供了 arm64-v8a 的 OSG 3.6.5 (GLES3) 预编译静态库。
# 其它 ABI 使用占位实现，保证工程仍能整体打包。
# OSG 头文件与架构无关，这里对所有 ABI 都加入包含路径，
# 保证 IDE (clangd) 用任意 ABI 的编译数据库解析代码时也能找到 <osg/...>。
set(OSG_INCLUDE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/libs/OpenSceneGraph/arm64-v8a/include")
if(EXISTS "${OSG_INCLUDE_DIR}")
    include_directories("${OSG_INCLUDE_DIR}")
endif()

if(ANDROID_ABI STREQUAL "arm64-v8a")
    set(OSG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libs/OpenSceneGraph/${ANDROID_ABI}")
    link_directories("${OSG_ROOT}/lib" "${OSG_ROOT}/lib/osgPlugins-3.6.5")

    set(OSG_NATIVE_SRC
            osgnativelib.cpp
            LoaderBucket.cpp
            LoaderLink.cpp
            LoaderBell.cpp
            LoaderBoom.cpp
            LoaderBody.cpp
            GnssAntenna.cpp
            ExcavatorCrawlerBody.cpp
            ExcavatorBoom.cpp
            ExcavatorStick.cpp
            ExcavatorHydraulicWrist.cpp
            ExcavatorTiltWrist.cpp
            ExcavatorBucket.cpp
            GraderBody.cpp
            GraderBlade.cpp
            BulldozerBody.cpp
            BulldozerPushArm.cpp
            BulldozerBlade.cpp
            RollerBody.cpp
            RollerArm.cpp
            RollerDrum.cpp
    )
    set(OSG_EXTRA_LIBS
            osgdb_obj
            osgViewer
            osgGA
            osgUtil
            osgDB
            osg
            OpenThreads)
else()
    message(STATUS "OSG static libs are only available for arm64-v8a, using stub implementation for ${ANDROID_ABI}")
    set(OSG_NATIVE_SRC osgnativelib_stub.cpp)
    set(OSG_EXTRA_LIBS "")
endif()

add_library(
        osgnativelib
        SHARED
        ${OSG_NATIVE_SRC}
)

if(ANDROID_ABI STREQUAL "arm64-v8a")
    # OSG 是以静态库方式编译的。
    target_compile_definitions(osgnativelib PRIVATE OSG_LIBRARY_STATIC)
endif()

find_library(gles3-lib GLESv3)
find_library(egl-lib EGL)

target_link_libraries(
        osgnativelib
        ${OSG_EXTRA_LIBS}
        ${gles3-lib}
        ${egl-lib}
        z
        ${log-lib}
)
