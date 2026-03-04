cmake_minimum_required(VERSION 2.8)
set(ToolKit_Root ${CMAKE_CURRENT_SOURCE_DIR}/3rdpart/CMICT_ToolKit/src)
set(APPNAME PlayBackKit)
set(CMAKE_CXX_STANDARD 11)
project(${APPNAME})
option(ENABLE_RTPPROXY "Enable RTPPROXY" true)
ADD_DEFINITIONS(-DENABLE_RTPPROXY)

ADD_DEFINITIONS(-DTIXML_USE_STL)

#set(CMAKE_BUILD_TYPE "Release")

if(${CMAKE_BUILD_TYPE} MATCHES "Release")
    message(STATUS "Release版本")
    set(BuildType "Release")
else()
    set(BuildType "Debug")
    message(STATUS "Debug版本")
endif()
 IF (WIN32)  
 add_definitions(-DUSE_IMPORT_EXPORT)
add_definitions(-DUSE_WINDOWS_DLL_SEMANTICS)
 INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty-win/ffmpeg/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty-win/pthreads)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty-win/libevent/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty-win/)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty-win/sys)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty-win/hiredis)
ELSE()
message ("ffmpeg dir "  ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/ffmpeg/include)
message ("ffmpeg dir "  ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/ffmpeg/include)

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/ffmpeg/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/h264bitstream)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/libevent/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/libevent)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/libevent/include/event2)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/hiredis)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/${LINUX_SYS_TYPE}/hiredis/include/hiredis)
 ENDIF()

 #使能c++11
set(CMAKE_CXX_STANDARD 11)
#设置库文件路径
#set(LIBRARY_OUTPUT_PATH ${PROJECT_BINARY_DIR}/lib)
 LINK_DIRECTORIES(${LIBRARY_OUTPUT_PATH})
 
 
if (NOT WIN32)
if(${CMAKE_BUILD_TYPE} MATCHES "Release")
    add_compile_options(-fPIC -Wall -Wno-unused-variable -Wno-unused-value -O3)
	message("will build as release ")
else()
    add_compile_options(-fPIC -Wall -Wno-unused-variable -Wno-unused-value -g -O0)
	message("will build as debug  ")
endif ()
endif()
 
 
 set(PlayBack_Root ${CMAKE_CURRENT_SOURCE_DIR}/)
 file(GLOB PlayBackKit_src_list ${PlayBack_Root}/*.cpp  )


 
 

 
  include_directories(${ToolKit_Root})
   add_library(PlayBackKit STATIC ${PlayBackKit_src_list})


 


#使能c++11
set(CMAKE_CXX_STANDARD 11)

if(NOT WIN32)
    add_compile_options(-Wno-deprecated-declarations)
    add_compile_options(-Wno-predefined-identifier-outside-function)
endif()

 


 
























