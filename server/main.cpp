/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include <signal.h>
#include <iostream>
#include "Util/File.h"
#include "Util/logger.h"
#include "Util/SSLBox.h"
#include "Util/onceToken.h"
#include "Util/CMD.h"
#include "Network/TcpServer.h"
#include "Network/UdpServer.h"
#include "Poller/EventPoller.h"
#include "Common/config.h"
#include "Rtsp/RtspSession.h"
#include "Rtmp/RtmpSession.h"
#include "Shell/ShellSession.h"
#include "Http/WebSocketSession.h"
#include "Rtp/RtpServer.h"
#include "WebApi.h"
#include "WebHook.h"
#include "Util/TimeTicker.h"
#include  "Util/uv_errno.h"
#include"Util/CRSACrypto.h"
#if defined(ENABLE_WEBRTC)
#include "../webrtc/WebRtcTransport.h"
#include "../webrtc/WebRtcSession.h"
#endif

#if defined(ENABLE_SRT)
#include "../srt/SrtSession.hpp"
#include "../srt/SrtTransport.hpp"
#endif

#include "1078/1078MediaServer.h"

#if defined(ENABLE_VERSION)
#include "Version.h"
#include "jsoncpp/version.h"
#endif
#include "NatsHook/NatsWrap.h"
#include "./EnvData/RedisWrap.h"
#if !defined(_WIN32)
#include "System.h"
#endif//!defined(_WIN32)

using namespace std;
using namespace toolkit;
using namespace mediakit;
std::string g_sRunnerID;
namespace mediakit {
////////////HTTP配置///////////
namespace Http {
#define HTTP_FIELD "http."
const string kPort = HTTP_FIELD"port";
const string kSSLPort = HTTP_FIELD"sslport";
onceToken token1([](){
    mINI::Instance()[kPort] = 80;
    mINI::Instance()[kSSLPort] = 443;
},nullptr);
}//namespace Http

////////////SHELL配置///////////
namespace Shell {
#define SHELL_FIELD "shell."
const string kPort = SHELL_FIELD"port";
onceToken token1([](){
    mINI::Instance()[kPort] = 9000;
},nullptr);
} //namespace Shell

////////////RTSP服务器配置///////////
namespace Rtsp {
#define RTSP_FIELD "rtsp."
const string kPort = RTSP_FIELD"port";
const string kSSLPort = RTSP_FIELD"sslport";
onceToken token1([](){
    mINI::Instance()[kPort] = 554;
    mINI::Instance()[kSSLPort] = 332;
},nullptr);

} //namespace Rtsp

////////////RTMP服务器配置///////////
namespace Rtmp {
#define RTMP_FIELD "rtmp."
const string kPort = RTMP_FIELD"port";
const string kSSLPort = RTMP_FIELD"sslport";
onceToken token1([](){
    mINI::Instance()[kPort] = 1935;
    mINI::Instance()[kSSLPort] = 19350;
},nullptr);
} //namespace RTMP

    ////////////Rtp代理相关配置///////////
    namespace RtpProxy {
        #define RTP_PROXY_FIELD "rtp_proxy."
        const string kPort = RTP_PROXY_FIELD"port";
        onceToken token1([](){
            mINI::Instance()[kPort] = 10000;
        },nullptr);
    } //namespace RtpProxy
    namespace Jtt1078Proxy {
#define JTT1078_PROXY_FIELD "Jtt_1078_proxy."
        const string kPort = JTT1078_PROXY_FIELD"port";
        onceToken token1([]() {
            mINI::Instance()[kPort] = 20000;
        }, nullptr);
    } //namespace RtpProxy
    ////////////media服务注册信息相关配置///////////
    namespace SvcRegConfig {
		#define SVC_REG_CFG_FIELD "server_config."

    	//nats server address
    	const string kNatsAddr = SVC_REG_CFG_FIELD"natsAddr";
    	//版本号
    	const string kVersion = SVC_REG_CFG_FIELD"version";
    	//消息类型，1：通知，2：请求，3：命令
    	const string kMsgType = SVC_REG_CFG_FIELD"msgType";
    	//起始消息标识号
    	const string kTraceId = SVC_REG_CFG_FIELD"traceId";
    	//发起消息标识号
    	const string kSpanId = SVC_REG_CFG_FIELD"spanId";
    	//发起时间
    	const string kSndDatetime = SVC_REG_CFG_FIELD"sndDatetime";
    	//发起服务分组
    	const string kSndSysGroup = SVC_REG_CFG_FIELD"sndSysGroup";
    	//发起服务编号
    	const string kSndSysId = SVC_REG_CFG_FIELD"sndSysId";
    	//发起服务名称
    	const string kSndSysName = SVC_REG_CFG_FIELD"sndSysName";
   
    	//发起服务端口号(int)
    	const string kSndPort = SVC_REG_CFG_FIELD"port";
    	//接收系统分组
    	const string kRcvSysGroup = SVC_REG_CFG_FIELD"rcvSysGroup";
    	//topic
    	const string kTopic = SVC_REG_CFG_FIELD"topic";
    	//replyTo
    	const string kReplyTo = SVC_REG_CFG_FIELD"replyTo";

    	//服务分组
    	const string kGroup = SVC_REG_CFG_FIELD"group";
    	//服务编码
    	const string kServiceId = SVC_REG_CFG_FIELD"serviceId";
    	//服务名称
    	const string kServiceName = SVC_REG_CFG_FIELD"serviceName";
		//发起服务IP
		const string kCluster_ip = SVC_REG_CFG_FIELD"cluster_ip"; //内网集群ip SIP http调用

																  //发起服务IP
		const string kRecvStreamIp = SVC_REG_CFG_FIELD"recv_stream_ip"; //收流IP 内网
//		const string kRecvStreamPubIp = SVC_REG_CFG_FIELD"recv_stream_pub_ip"; //收流IP 公网


		const string kStreamPlayIP = SVC_REG_CFG_FIELD"stream_play_ip"; //播放IP 内网
//		const string kStreamPlayPubIP = SVC_REG_CFG_FIELD"stream_play_pub_ip"; //播放IP 公网

		const string kFileServerInterfaceType = SVC_REG_CFG_FIELD"file_server_interface_type";

		const string kStrFtpServerIP = SVC_REG_CFG_FIELD"ftp_server_ip";
		const string kStrFtpServerPort = SVC_REG_CFG_FIELD"ftp_server_port";
		const string kStrFtpServerUser = SVC_REG_CFG_FIELD"ftp_server_user";
		const string kStrFtpServerPassword = SVC_REG_CFG_FIELD"ftp_server_password";
		const string kStrFtpServerDir = SVC_REG_CFG_FIELD"ftp_server_dir";

    	//服务端口(int)
    	const string kPort = SVC_REG_CFG_FIELD"port";
    	//服务路径
    	const string kContextPath = SVC_REG_CFG_FIELD"contextPath";
    	//服务运行ID
    	const string kRunnerId = SVC_REG_CFG_FIELD"runnerId";
		//redis addr 
    	const string kRedisIp = SVC_REG_CFG_FIELD"RedisIp";
		const string kRedisPort = SVC_REG_CFG_FIELD"RedisPort";
		const string kRedisPass = SVC_REG_CFG_FIELD"RedisPass";
	

    	onceToken token1([](){
    		mINI::Instance()[kNatsAddr] = "192.168.105.149:30658";

    		mINI::Instance()[kVersion] = "dev-1";
    		mINI::Instance()[kMsgType] = "1";
    		mINI::Instance()[kTraceId] = "xxxxx01";
    		mINI::Instance()[kSpanId] = "xxxxx02";
    		mINI::Instance()[kSndDatetime] = "2020-01-01 12:00:00";
    		mINI::Instance()[kSndSysGroup] = "media";
    		mINI::Instance()[kSndSysId] = "media";
    		mINI::Instance()[kSndSysName] = "媒体服务";
    		mINI::Instance()[kSndPort] = 8080;
    		mINI::Instance()[kRcvSysGroup] = "media";
    		mINI::Instance()[kTopic] = "service-register";
    		mINI::Instance()[kReplyTo] = "replyToGroup01";

    		mINI::Instance()[kGroup] = "media";
    		mINI::Instance()[kServiceId] = "media";
    		mINI::Instance()[kServiceName] = "媒体服务";
    		 
    		mINI::Instance()[kPort] = 8080;
    		mINI::Instance()[kContextPath] = "/onecity/cc/vp/media";
    		mINI::Instance()[kRunnerId] = "1122333";
//			mINI::Instance()[kRedisIp] = "192.168.105.149";
//			mINI::Instance()[kRedisPort] = "31508";
//			mINI::Instance()[kRedisPass] = "123456";
			 
			mINI::Instance()[kCluster_ip] = "127.0.0.1";
			mINI::Instance()[kRecvStreamIp] = "127.0.0.1";
			mINI::Instance()[kStreamPlayIP] = "127.0.0.1";

			mINI::Instance()[kFileServerInterfaceType] = 1;

			mINI::Instance()[kStrFtpServerIP] = "127.0.0.1";
			mINI::Instance()[kStrFtpServerPort] = "21";
			mINI::Instance()[kStrFtpServerUser] = "uftp";
			mINI::Instance()[kStrFtpServerPassword] = "uftp";
			mINI::Instance()[kStrFtpServerDir] = "/home/uftp";
    	},nullptr);
    }//namespace SvcRegConfig

}  // namespace mediakit

void printCodeVersionInfo()
{
#if defined(ENABLE_VERSION)
	InfoL << "GitBranch=" << branch_name;
	InfoL << "GitCodeVersion=" << commit_hash;
    InfoL << "BuildDate=" << build_time;

#endif
}
void  UpLoadRecordFile(std::string sFilePath, _tagSipInviteInfo inviteInfo);
class CMD_main : public CMD {
public:
    CMD_main() {
        _parser.reset(new OptionParser(nullptr));

#if !defined(_WIN32)
        (*_parser) << Option('d',/*该选项简称，如果是\x00则说明无简称*/
                             "daemon",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgNone,/*该选项后面必须跟值*/
                             nullptr,/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "是否以Daemon方式启动",/*该选项说明文字*/
                             nullptr);
#endif//!defined(_WIN32)

        (*_parser) << Option('l',/*该选项简称，如果是\x00则说明无简称*/
                             "level",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             to_string(LTrace).data(),/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "日志等级,LTrace~LError(0~4)",/*该选项说明文字*/
                             nullptr);

        (*_parser) << Option('m',/*该选项简称，如果是\x00则说明无简称*/
                             "max_day",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             "7",/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "日志最多保存天数",/*该选项说明文字*/
                             nullptr);
        (*_parser) << Option('p',/*该选项简称，如果是\x00则说明无简称*/
                             "print_cert_log",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             "",/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "打印授权内容",/*该选项说明文字*/
                             nullptr);
        (*_parser) << Option('c',/*该选项简称，如果是\x00则说明无简称*/
                             "config",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             (exeDir() + "config.ini").data(),/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "配置文件路径",/*该选项说明文字*/
                             nullptr);

        (*_parser) << Option('s',/*该选项简称，如果是\x00则说明无简称*/
                             "ssl",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             (exeDir() + "default.pem").data(),/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "ssl证书文件或文件夹,支持p12/pem类型",/*该选项说明文字*/
                             nullptr);
             (*_parser) << Option('cert',/*该选项简称，如果是\x00则说明无简称*/
                             "cert",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             (exeDir() + "MediaServer.cert").data(),/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "授权证书",/*该选项说明文字*/
                             nullptr);
        (*_parser) << Option('t',/*该选项简称，如果是\x00则说明无简称*/
                             "threads",/*该选项全称,每个选项必须有全称；不得为null或空字符串*/
                             Option::ArgRequired,/*该选项后面必须跟值*/
                             to_string(thread::hardware_concurrency()).data(),/*该选项默认值*/
                             false,/*该选项是否必须赋值，如果没有默认值且为ArgRequired时用户必须提供该参数否则将抛异常*/
                             "启动事件触发线程数",/*该选项说明文字*/
                             nullptr);

#if defined(ENABLE_VERSION)
        (*_parser) << Option('v', "version", Option::ArgNone, nullptr, false, "显示版本号",
                             [](const std::shared_ptr<ostream> &stream, const string &arg) -> bool {
                                 //版本信息
                                 *stream << "编译日期: " << __DATE__ << std::endl;
								 *stream << "当前git分支: " << branch_name << std::endl;
								 *stream << "当前git hash值: " << commit_hash << std::endl;
                                 throw ExitException();
                             });
#endif
    }

    ~CMD_main() override{}
    const char *description() const override{
        return "主程序命令参数";
    }
};
 
#if !defined(_WIN32)
static void inline listen_shell_input(){
    cout << "> 欢迎进入命令模式，你可以输入\"help\"命令获取帮助" << endl;
    cout << "> " << std::flush;

    signal(SIGTTOU,SIG_IGN);
    signal(SIGTTIN,SIG_IGN);

    SockUtil::setNoBlocked(STDIN_FILENO);
    auto oninput = [](int event) {
        if (event & EventPoller::Event_Read) {
            char buf[1024];
            int n = read(STDIN_FILENO, buf, sizeof(buf));
            if (n > 0) {
                buf[n] = '\0';
                try {
                    CMDRegister::Instance()(buf);
                    cout << "> " << std::flush;
                } catch (ExitException &ex) {
                    InfoL << "ExitException";
                    kill(getpid(), SIGINT);
                } catch (std::exception &ex) {
                    cout << ex.what() << endl;
                }
            } else {
                DebugL << get_uv_errmsg();
                EventPollerPool::Instance().getFirstPoller()->delEvent(STDIN_FILENO);
            }
        }

        if (event & EventPoller::Event_Error) {
            WarnL << "Event_Error";
            EventPollerPool::Instance().getFirstPoller()->delEvent(STDIN_FILENO);
        }
    };
    EventPollerPool::Instance().getFirstPoller()->addEvent(STDIN_FILENO, EventPoller::Event_Read | EventPoller::Event_Error | EventPoller::Event_LT,oninput);
}
#endif//!defined(_WIN32)

//全局变量，在WebApi中用于保存配置文件用
string g_ini_file;
bool StartPlayBackServer(void *, int nSize);
int start_main(int argc,char *argv[]) {
    {
        CMD_main cmd_main;
        try {
            cmd_main.operator()(argc, argv);
        } catch (ExitException &) {
            return 0;
        } catch (std::exception &ex) {
            cout << ex.what() << endl;
            return -1;
        }
        bool bPrintRunCertCheckLog = false;
        bool bDaemon = cmd_main.hasKey("daemon");
        LogLevel logLevel = (LogLevel) cmd_main["level"].as<int>();
        bPrintRunCertCheckLog= cmd_main["print_cert_log"].as<bool>();
        logLevel = MIN(MAX(logLevel, LTrace), LError);
        g_ini_file = cmd_main["config"];
        string ssl_file = cmd_main["ssl"];
        string run_cert_file = cmd_main["cert"];

        int threads = cmd_main["threads"];

        //设置日志
        Logger::Instance().add(std::make_shared<ConsoleChannel>("ConsoleChannel", logLevel));
#ifndef ANDROID
        auto fileChannel = std::make_shared<FileChannel>("FileChannel", exeDir() + "log/", logLevel);
        //日志最多保存天数
        fileChannel->setMaxDay(cmd_main["max_day"]);
        Logger::Instance().add(fileChannel);
#endif//

#if !defined(_WIN32)
        pid_t pid = getpid();
        bool kill_parent_if_failed = true;
        if (bDaemon) {
            //启动守护进程
            System::startDaemon(kill_parent_if_failed);
        }
        //开启崩溃捕获等
        System::systemSetup();
#endif//!defined(_WIN32)

        //启动异步日志线程
        Logger::Instance().setWriter(std::make_shared<AsyncLogWriter>());

        //加载配置文件，如果配置文件不存在就创建一个
        loadIniConfig(g_ini_file.data());
#if defined(ENABLE_VERSION)
        printCodeVersionInfo();

#endif
#ifndef WIN32
		int nCpuCount = os_get_logical_cores();
		unsigned long long llMemSize = os_get_sys_total_size();
		unsigned long long  diskSize = os_get_free_space(exeDir().c_str());
		InfoL << "cpucount " << nCpuCount << " memsize " << llMemSize<< "disk size " << diskSize;
#endif
        bool bCheckRunCertOk = false;
#ifdef _WIN32
        bCheckRunCertOk = true;
#else
#endif
        std::string sCertFileData = File::loadFile(run_cert_file.data());
        InfoL << "授权文件内容" << sCertFileData;
        std::string sPrivateKey = File::loadFile(run_cert_file.data());
        CRSACrypto  croptoEntity;
        bool bRet = croptoEntity.loadPrivateKeyStr(sServerRunPrivateKey);
        InfoL << "加载授权私钥 返回 " << bRet;
        if (bRet)
        {
            std::string sDecodeData = croptoEntity.decrypt(sCertFileData);
            if(bPrintRunCertCheckLog)
                InfoL << "解码授权内容  " << sDecodeData;
            if (sDecodeData.length())
            {
                Json::Reader jsonReader;
                Json::Value root;
                bRet = jsonReader.parse(sDecodeData, root);
                
                vector<map<string, string> >  netInterfaceList = SockUtil::getInterfaceList();
                {

                    int nSize = netInterfaceList.size();
                    for (int i = 0; i < nSize; i++)
                    {
                        std::string  sMacAddr = netInterfaceList.at(i)["mac_addr"];
                        std::string  sIPAddr = netInterfaceList.at(i)["ip"];
                        
                            InfoL << "mac_addr  " << sMacAddr;
                            InfoL << "ip_addr  " << sIPAddr;

                        if (root.isMember("ip_addr") || root.isMember("mac_addr"))
                        {
                            std::string sEncodeIp = root["ip_addr"].asCString();;
                            std::string sEncodeMacAddr = root["mac_addr"].asCString();;
                            if (sEncodeIp.length()&& sEncodeIp == sIPAddr)
                            {
                                bCheckRunCertOk = true;
                                
                            }
                            if (sEncodeMacAddr.length() && sEncodeMacAddr == sMacAddr)
                            {
                                bCheckRunCertOk = true;

                            }
                        }
                        if (root.isMember("app_name") )
                        {
                            std::string sEncodeAppName = root["app_name"].asCString();;
                            if (sEncodeAppName.length()&&sEncodeAppName != "MediaServer")
                            {
                                bCheckRunCertOk = false;
                                break;
                            }
                        }
                    }
                }
            }
           
        }
        if (!bCheckRunCertOk)
        {
                InfoL << "run cert file check error  授权文件检测失败";
                return 0;
        }
		bool bInitRedis = false;
		int nMakeMediaUrlUseRedis = 0;
		nMakeMediaUrlUseRedis= (int)mINI::Instance()[General::make_stream_url_use_redis];
		InfoL << "will use redis to make media url " << nMakeMediaUrlUseRedis;
        if(!File::is_dir(ssl_file.data())){
            //不是文件夹，加载证书，证书包含公钥和私钥
            //SSL_Initor::Instance().loadCertificate(ssl_file.data());
        } else {
            //加载文件夹下的所有证书
            File::scanDir(ssl_file, [](const string &path, bool isDir) {
                if (!isDir) {
                    //最后的一个证书会当做默认证书(客户端ssl握手时未指定主机)
                    SSL_Initor::Instance().loadCertificate(path.data());
                }
                return true;
            });
        }

        uint16_t shellPort = mINI::Instance()[Shell::kPort];
        uint16_t rtspPort = mINI::Instance()[Rtsp::kPort];
        uint16_t rtspsPort = mINI::Instance()[Rtsp::kSSLPort];
        uint16_t rtmpPort = mINI::Instance()[Rtmp::kPort];
        uint16_t rtmpsPort = mINI::Instance()[Rtmp::kSSLPort];
        uint16_t httpPort = mINI::Instance()[Http::kPort];
        uint16_t httpsPort = mINI::Instance()[Http::kSSLPort];
        uint16_t rtpPort = mINI::Instance()[RtpProxy::kPort];
        uint16_t us1078Port = mINI::Instance()[Jtt1078Proxy::kPort];

        //设置poller线程数,该函数必须在使用CMICT_ToolKit网络相关对象之前调用才能生效
        EventPollerPool::setPoolSize(threads);

        //简单的telnet服务器，可用于服务器调试，但是不能使用23端口，否则telnet上了莫名其妙的现象
        //测试方法:telnet 127.0.0.1 9000
        auto shellSrv = std::make_shared<TcpServer>();

        //rtsp[s]服务器, 可用于诸如亚马逊echo show这样的设备访问
        auto rtspSrv = std::make_shared<TcpServer>();;
        auto rtspSSLSrv = std::make_shared<TcpServer>();;

        //rtmp[s]服务器
        auto rtmpSrv = std::make_shared<TcpServer>();;
        auto rtmpsSrv = std::make_shared<TcpServer>();;

        //http[s]服务器
        auto httpSrv = std::make_shared<TcpServer>();;
        auto httpsSrv = std::make_shared<TcpServer>();;

#if defined(ENABLE_RTPPROXY)
        //GB28181 rtp推流端口，支持UDP/TCP
        auto rtpServer = std::make_shared<RtpServer>();
#endif//defined(ENABLE_RTPPROXY)


#if defined(ENABLE_1078)
        //GB28181 rtp推流端口，支持UDP/TCP
        auto p078MediaServer = std::make_shared<C1078MediaServer>();
#endif//defined(ENABLE_RTPPROXY)
#if defined(ENABLE_WEBRTC)
        //webrtc udp服务器
        auto rtcSrv = std::make_shared<UdpServer>();
        rtcSrv->setOnCreateSocket([](const EventPoller::Ptr &poller, const Buffer::Ptr &buf, struct sockaddr *, int) {
            if (!buf) {
                return Socket::createSocket(poller, false);
            }
            auto new_poller = WebRtcSession::queryPoller(buf);
            if (!new_poller) {
                //该数据对应的webrtc对象未找到，丢弃之
                return Socket::Ptr();
            }
            return Socket::createSocket(new_poller, false);
        });
        uint16_t rtcPort = mINI::Instance()[RTC::kPort];
#endif//defined(ENABLE_WEBRTC)

#if defined(ENABLE_SRT)
        auto srtSrv = std::make_shared<UdpServer>();
        srtSrv->setOnCreateSocket([](const EventPoller::Ptr &poller, const Buffer::Ptr &buf, struct sockaddr *, int) {
            if (!buf) {
                return Socket::createSocket(poller, false);
            }
            auto new_poller = SRT::SrtSession::queryPoller(buf);
            if (!new_poller) {
                //握手第一阶段
                return Socket::createSocket(poller, false);
            }
            return Socket::createSocket(new_poller, false);
        });

        uint16_t srtPort = mINI::Instance()[SRT::kPort];
#endif //defined(ENABLE_SRT)

        try {
            //rtsp服务器，端口默认554
            if (rtspPort) { rtspSrv->start<RtspSession>(rtspPort); }
            //rtsps服务器，端口默认322
            if (rtspsPort) { rtspSSLSrv->start<RtspSessionWithSSL>(rtspsPort); }

            //rtmp服务器，端口默认1935
            if (rtmpPort) { rtmpSrv->start<RtmpSession>(rtmpPort); }
            //rtmps服务器，端口默认19350
            if (rtmpsPort) { rtmpsSrv->start<RtmpSessionWithSSL>(rtmpsPort); }

            //http服务器，端口默认80
            if (httpPort) { httpSrv->start<HttpSession>(httpPort); }
            //https服务器，端口默认443
            if (httpsPort) { httpsSrv->start<HttpsSession>(httpsPort); }

            //telnet远程调试服务器
           // if (shellPort) { shellSrv->start<ShellSession>(shellPort); }

#if defined(ENABLE_RTPPROXY)
            //创建rtp服务器
            if (rtpPort) { rtpServer->start(rtpPort); }
#endif//defined(ENABLE_RTPPROXY)
#if defined(ENABLE_1078)
            //创建rtp服务器
            if (us1078Port) { p078MediaServer->start(us1078Port); }
#endif//defined(ENABLE_RTPPROXY)
#if defined(ENABLE_WEBRTC)
            //webrtc udp服务器
            if (rtcPort) { rtcSrv->start<WebRtcSession>(rtcPort); }
#endif//defined(ENABLE_WEBRTC)


#if defined(ENABLE_SRT)
        // srt udp服务器
        if(srtPort){
            srtSrv->start<SRT::SrtSession>(srtPort);
        }
#endif//defined(ENABLE_SRT)

        } catch (std::exception &ex) {
            WarnL << "端口占用或无权限:" << ex.what() << endl;
            ErrorL << "程序启动失败，请修改配置文件中端口号后重试!" << endl;
            sleep(1);
#if !defined(_WIN32)
            if (pid != getpid() && kill_parent_if_failed) {
                //杀掉守护进程
                kill(pid, SIGINT);
            }
#endif
            return -1;
        }
		std::string server;
		uint32_t netId;
		
		// default setting
		//nats://192.168.105.149:30658
        server = mINI::Instance()[SvcRegConfig::kNatsAddr];    //"192.168.105.149:30658"
		// register netId
		netId = 123;
		g_sRunnerID = GenerateUUIDWithoutDelim();
        installWebApi();
        CNatsWrap::GetInstance()->SetNatsServerUrl(server);
		bool bCon = CNatsWrap::GetInstance()->Connect();
        if (bCon)
		{
			std::string sRegValuie = GetNatsRegistJson().toStyledString();
			CNatsWrap::GetInstance()->PublishMessage(NATS_TOPIC_REGIST, (char*)sRegValuie.c_str());
            InfoL << "connect to Nats Server" << server.c_str() << "success";
		}
		else
		{
			if (!atoi(mINI::Instance()[PlayBack::kUseLocalHook].c_str()))
			{
			#ifndef _MSC_VER
				ErrorL << "connect to Nats Server" << server.c_str() << "fail will Quit";
				return 0;
				#endif // !_MSC_VER
			}

		}
  

/*		//if (nMakeMediaUrlUseRedis)
		{
			bInitRedis=ConnectToRedis(mINI::Instance()[SvcRegConfig::kRedisIp], atoi(mINI::Instance()[SvcRegConfig::kRedisPort].c_str()),
				mINI::Instance()[SvcRegConfig::kRedisPass]);
#ifndef _MSC_VER
			if (!bInitRedis)
			{
				ErrorL << "connect to Redis  Server" << mINI::Instance()[SvcRegConfig::kRedisIp] << " " << mINI::Instance()[SvcRegConfig::kRedisPort] << " " << mINI::Instance()[SvcRegConfig::kRedisPass] << "fail will Quit";
				return 0;
			}
#endif // !_MSC_VER

			
		}
*/
        InfoL << "已启动http api 接口";
        installWebHook();
        InfoL << "已启动http hook 接口";

        #if !defined(_WIN32) && !defined(ANDROID)
        if (!bDaemon) {
            //交互式shell输入
            listen_shell_input();
        }
        #endif
		StartPlayBackServer(NULL,0);

 
		//设置退出信号处理函数
        static semaphore sem;
        signal(SIGINT, [](int) {
            InfoL << "SIGINT:exit";
            signal(SIGINT, SIG_IGN);// 设置退出信号
            sem.post();
        });// 设置退出信号

#if !defined(_WIN32)
        signal(SIGHUP, [](int) { mediakit::loadIniConfig(g_ini_file.data()); });
#endif
        sem.wait();
    }
    unInstallWebApi();
    unInstallWebHook();
    //休眠1秒再退出，防止资源释放顺序错误
    InfoL << "程序退出中,请等待...";
    sleep(1);
    InfoL << "程序退出完毕!";
    return 0;
}

#ifndef DISABLE_MAIN
int main(int argc,char *argv[]) {
    return start_main(argc,argv);
}
#endif //DISABLE_MAIN


