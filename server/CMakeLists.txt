
include_directories(../3rdpart)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../nats/)
if (WIN32)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../thirdpaty_win/Nats-C/vf/src/)

link_directories(${CMAKE_CURRENT_SOURCE_DIR}/../thirdpaty_win/lib)
 
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/libevent/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/ffmpeg/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/pthreads/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/hiredis/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/hiredis/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/aws-sdk/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/iconv)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/ftpclient/lib)

else()
 LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/libevent/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/ffmpeg/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/hiredis/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/aws-sdk/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/ftpclient/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/nats/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/openssl/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/protobuf/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/uuid/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/protobuf-c/lib)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/curl/lib)




#因为考虑到不同系统适配 很可能是源码编译，但不同平台编译后 有的库文件路径是lib有的是lib64 所以这里链接库路径全加上了
endif()


 IF (WIN32)  
 INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/ffmpeg/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/pthreads)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/libevent/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/sys)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/aws-sdk/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/ftpclient/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/iconv)
ELSE()
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/ffmpeg/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/h264bitstream)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/libevent/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/curl/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/libevent)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/hiredis/include/hiredis)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/libevent/include/event2)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/aws-sdk/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/ftpclient/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/nats)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/nats/include)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/openssl/include)
 ENDIF()
 INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/)
 INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback)
 INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/EnvData)
file(GLOB jsoncpp_src_list ../3rdpart/jsoncpp/*.cpp ../3rdpart/jsoncpp/*.h )
file(GLOB MediaServer_src_list ./*.cpp ./*.h ./NatsHook/*.cpp   ./NatsHook/*.h ./EnvData/*.cpp )
add_library(jsoncpp STATIC ${jsoncpp_src_list})
if (MSVC)
  
else()
 
endif()
#message(STATUS ${MediaServer_src_list})

# 添加git版本信息
set(COMMIT_HASH "Git_NotFound_Unkown_commit")
set(BRANCH_NAME "Git_NotFound_Unkown_branch")
set(BUILD_TIME "")

string(TIMESTAMP BUILD_TIME "%Y/%m/%d-%H:%M:%S")

find_package(Git QUIET)
if(GIT_FOUND)
	execute_process(
			COMMAND ${GIT_EXECUTABLE} log -1 --pretty=format:%H
			OUTPUT_VARIABLE COMMIT_HASH
			OUTPUT_STRIP_TRAILING_WHITESPACE
			ERROR_QUIET
			WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../
	)
	execute_process(
			COMMAND ${GIT_EXECUTABLE} symbolic-ref --short -q HEAD
			OUTPUT_VARIABLE BRANCH_NAME
			OUTPUT_STRIP_TRAILING_WHITESPACE
			ERROR_QUIET
			WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../
	)
endif()

message(STATUS "Git version is ${BRANCH_NAME}:${COMMIT_HASH}:${BUILD_TIME}")

configure_file(
		${CMAKE_CURRENT_SOURCE_DIR}/version.h.ini
		${CMAKE_BINARY_DIR}/Version.h
		@ONLY
)
include_directories(${CMAKE_BINARY_DIR})
#add_definitions(-DENABLE_VERSION)

add_executable(MediaServer ${MediaServer_src_list})
add_subdirectory(Playback  PlayBackKit)
if(MSVC)
	set_target_properties(MediaServer PROPERTIES COMPILE_FLAGS  ${VS_FALGS} )
else()
	install(TARGETS MediaServer DESTINATION ${INSTALL_PATH_EXECUTABLE})
endif()

 if (CMAKE_SYSTEM_NAME MATCHES "Linux")
  SET(FFMPEG_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/ffmpeg)
 SET(AWS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/aws-sdk)
 SET(LIBEVENT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/libevent)
  message("redus xxxxxriit" ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/hireis)
 	target_link_libraries(MediaServer -Wl,--start-group jsoncpp ${LINK_LIB_LIST} 
	
   PlayBackKit
${AWS_ROOT}/lib/libaws-cpp-sdk-s3.a
${AWS_ROOT}/lib/libaws-cpp-sdk-core.a
${AWS_ROOT}/lib/libaws-crt-cpp.a 
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/curl/lib/libcurl.a
s2n
${AWS_ROOT}/lib/libaws-c-auth.a 
${AWS_ROOT}/lib/libaws-c-cal.a 
${AWS_ROOT}/lib/libaws-c-common.a 
${AWS_ROOT}/lib/libaws-c-compression.a
${AWS_ROOT}/lib/libaws-c-event-stream.a
${AWS_ROOT}/lib/libaws-c-http.a 
${AWS_ROOT}/lib/libaws-c-io.a 
${AWS_ROOT}/lib/libaws-c-mqtt.a 
${AWS_ROOT}/lib/libaws-c-s3.a
${AWS_ROOT}/lib/libaws-checksums.a

${LIBEVENT_ROOT}/lib/libevent.a
${LIBEVENT_ROOT}/lib/libevent_core.a
${LIBEVENT_ROOT}/lib/libevent_pthreads.a

${FFMPEG_ROOT}/lib/libavformat.a
${FFMPEG_ROOT}/lib/libavdevice.a
${FFMPEG_ROOT}/lib/libavfilter.a
${FFMPEG_ROOT}/lib/libavdevice.a
${FFMPEG_ROOT}/lib/libavcodec.a
${FFMPEG_ROOT}/lib/libavutil.a
${FFMPEG_ROOT}/lib/libpostproc.a
${FFMPEG_ROOT}/lib/libswresample.a
${FFMPEG_ROOT}/lib/libswscale.a
${FFMPEG_ROOT}/lib/libx264.a
${FFMPEG_ROOT}/lib/libx265.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/openssl/lib/libssl.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/openssl/lib/libcrypto.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/uuid/lib/libuuid.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/hiredis/lib/libhiredis.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/protobuf/lib/libprotobuf.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/protobuf-c/lib/libprotobuf-c.a
	rt
	m
	z
	dl
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/ftpclient/lib/libftpclient.a
${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty/${LINUX_SYS_TYPE}/nats/lib/libnats_static.a
	-Wl,--end-group)
 else ()
 	
	#target_link_libraries(MediaServer jsoncpp ${LINK_LIB_LIST}
	
	
	LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/aws-sdk/lib) 
 SET(FFMPEG_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/ffmpeg)
 SET(AWS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/aws-sdk)
 SET(EVENT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/libevent)
 
  message("redus riit" ${CMAKE_CURRENT_SOURCE_DIR}/Playback/3rdparty-win/hireis)
  message(STATUS "ENABLE_HLS defined")
target_link_libraries(MediaServer jsoncpp ${LINK_LIB_LIST} libevent libevent_core  PlayBackKit pthread libiconv 
	${FFMPEG_ROOT}/lib/avformat.lib
	${FFMPEG_ROOT}/lib/avdevice.lib
	${FFMPEG_ROOT}/lib/avfilter.lib
	${FFMPEG_ROOT}/lib/avdevice.lib
	${FFMPEG_ROOT}/lib/avcodec.lib
	${FFMPEG_ROOT}/lib/avutil.lib
	${FFMPEG_ROOT}/lib/postproc.lib
	${FFMPEG_ROOT}/lib/swresample.lib
	${FFMPEG_ROOT}/lib/swscale.lib
	hiredis.lib
 
	aws-cpp-sdk-s3.lib
	aws-cpp-sdk-core.lib

	libcurl-d_imp.lib
	ftpclient.lib
	)
endif()
 

 

 

 


