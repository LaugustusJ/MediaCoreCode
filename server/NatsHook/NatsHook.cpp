/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include <sstream>
#include "Util/logger.h"
#include "Util/onceToken.h"
#include "Util/NoticeCenter.h"
#include "Common/config.h"
#include "Common/MediaSource.h"
#include "Http/HttpRequester.h"
#include "Network/TcpSession.h"
#include "Rtsp/RtspSession.h"
#include "Http/HttpSession.h"
#include "../WebHook.h"
#include "../WebApi.h"
#include "NatsWrap.h"
#include "Common/config.h"
#include <math.h>
namespace Hook {
 
}
extern string g_sRunnerID;
 
static void parse_nats_response( const string &strRecvBody,const function<void(const Value &, const string &)> &fun) {
	  if (strRecvBody.length()==0) {
		auto errStr = StrPrinter << "[Nats Recv network err]:"   << endl;
		fun(Json::nullValue, errStr);
		return;
	}

	  try {
		  stringstream ss(strRecvBody);
		  Value result;
		  ss >> result;
		  if (result["code"].asInt() != 0) {
			  auto errStr = StrPrinter << "[json code]:" << "code=" << result["code"] << ",msg=" << result["msg"] << endl;
			  fun(Json::nullValue, errStr);
			  return;
		  }
		  fun(result, "");
	  }
	  catch (std::exception &ex) {
		  auto errStr = StrPrinter << "[parse json failed]:" << ex.what() << endl;
		  fun(Json::nullValue, errStr);
	  }
}

void do_nats_hook(const string &sTopic, const ArgsType &body, const function<void(const Value &, const string &)> &func)
{
	 
	 std::shared_ptr<Ticker> pTicker(new Ticker);
	 std::string sValue = body.toStyledString();
	 
	CNatsWrap::GetInstance()->PublishRequestMessage2(sTopic, (char*)sValue.c_str(),[func,  sTopic, pTicker,sValue]( const string &strRecvBody) mutable
	{
		 
		parse_nats_response(strRecvBody, [&](const Value &obj, const string &err)
		{
			if (func) {
				func(obj, err);
			}
			if (!err.empty()) {
				InfoL << "hook " << sTopic << " " << pTicker->elapsedTime() << "ms,failed" << err << ":" << sValue;
			}
			else if (pTicker->elapsedTime() > 500) {
				InfoL << "hook " << sTopic << " " << pTicker->elapsedTime() << "ms,success:" << sValue;
			}
		});
		return;
	},
		3000); 
}
Json::Value  GetWrapJson(ArgsType body, NATS_MSG_TYPE type, const std::string& topic)
{
	Json::Value jsonRet;
	jsonRet["head"] = GetNatsJsonHead(type, topic);
	jsonRet["body"] = body;

	return jsonRet;
}
Json::Value  GetNatsJsonHead(NATS_MSG_TYPE type, const std::string& topic)
{
	Json::Value jHead;
	Ticker _ticker;
	jHead["version"] = (std::string)mINI::Instance()[SvcRegConfig::kVersion];//"dev-1";
	if (type == NATS_MSG_TYPE_NOTIFY)
		jHead["msgType"] = "1";
	else if (type == NATS_MSG_TYPE_REQUEST)
		jHead["msgType"] = "2";
	else if (type == NATS_MSG_TYPE_CMD)
		jHead["msgType"] = "3";
	else if (type == NATS_MSG_TYPE_REQUEST)
		jHead["msgType"] = "0";
	std::string strSpanId = GenerateUUIDWithoutDelim();
	jHead["traceId"] = strSpanId; //(std::string)mINI::Instance()[SvcRegConfig::kTraceId];//"xxxxx01";
	jHead["spanId"] = strSpanId; //(std::string)mINI::Instance()[SvcRegConfig::kSpanId];//"xxxxx02";
	//jHead["sndDatetime"] = (std::string)_ticker.createdTime();//(std::string)mINI::Instance()[SvcRegConfig::kSndDatetime];//"2020-01-01 12:00:00";
	jHead["sndSysGroup"] = (std::string)mINI::Instance()[SvcRegConfig::kSndSysGroup];//"media";
	jHead["sndSysId"] = (std::string)mINI::Instance()[SvcRegConfig::kSndSysId];//"media";
	jHead["sndSysName"] = (std::string)mINI::Instance()[SvcRegConfig::kSndSysName];//"媒体服务";

	//jHead["cluster_ip"] = (std::string)mINI::Instance()[SvcRegConfig::kCluster_ip];//内网IP 供sip http 调用
	//jHead["recv_stream_ip"] = (std::string)mINI::Instance()[SvcRegConfig::kRecvStreamIp];//"收流ip";
	//std::string sRecvStreamPubIP = (std::string)mINI::Instance()[SvcRegConfig::kRecvStreamPubIp];//"收流公网ip";
	//jHead["stream_play_ip"] = (std::string)mINI::Instance()[SvcRegConfig::kStreamPlayIP];//"播放ip";
	//std::string sStreamPlayPubIP = (std::string)mINI::Instance()[SvcRegConfig::kStreamPlayPubIP];//"播放公网ip";

	//if (sRecvStreamPubIP.length())
		//jHead["recv_stream_pub_ip"] = sRecvStreamPubIP;
	//if (sStreamPlayPubIP.length())
		//jHead["stream_play_pub_ip"] = sStreamPlayPubIP;
	 
    jHead["sndPort"] = (int)mINI::Instance()[SvcRegConfig::kPort];//8080;
 

	jHead["rcvSysGroup"] = (std::string)mINI::Instance()[SvcRegConfig::kRcvSysGroup];//"media";
	if (!topic.empty())
		jHead["topic"] = topic;
	else
		jHead["topic"] = (std::string)mINI::Instance()[SvcRegConfig::kTopic];//"service-register";
	jHead["replyTo"] = (std::string)mINI::Instance()[SvcRegConfig::kReplyTo];//"replyToGroup01";
	return jHead;
}
Json::Value  GetNatsRegistJson()
{
	 
	Json::Value jRoot,   jBody;
	jRoot["head"] = GetNatsJsonHead(NATS_MSG_TYPE_NOTIFY);;
	jBody["group"] = (std::string)mINI::Instance()[SvcRegConfig::kGroup];//"media";
	jBody["serviceId"] = (std::string)mINI::Instance()[SvcRegConfig::kServiceId];//"media";
	jBody["serviceName"] = (std::string)mINI::Instance()[SvcRegConfig::kServiceName];//"媒体服务";
	
	
	//jBody["cluster_ip"]  = (std::string)mINI::Instance()[SvcRegConfig::kCluster_ip];//内网IP 供sip http 调用
	jBody["ip"] = (std::string)mINI::Instance()[SvcRegConfig::kCluster_ip];//内网IP 供sip http 调用

	//jBody["recv_stream_ip"]   = (std::string)mINI::Instance()[SvcRegConfig::kRecvStreamIp];//"收流ip";
	//std::string sRecvStreamPubIP  = (std::string)mINI::Instance()[SvcRegConfig::kRecvStreamPubIp];//"收流公网ip";
	//jBody["stream_play_ip"]  = (std::string)mINI::Instance()[SvcRegConfig::kStreamPlayIP];//"播放ip";
	//std::string sStreamPlayPubIP = (std::string)mINI::Instance()[SvcRegConfig::kStreamPlayPubIP];//"播放公网ip";

	//if (sRecvStreamPubIP.length())
	//	jBody["recv_stream_pub_ip"] = sRecvStreamPubIP;
	//if (sStreamPlayPubIP.length())
		//jBody["stream_play_pub_ip"] = sStreamPlayPubIP;


 

	   
	 
 
    jBody["port"] = (int)mINI::Instance()[SvcRegConfig::kPort];//8080;
	jBody["secret"] = (std::string)mINI::Instance()[API::kSecret];//secret;

	//jBody["pubIp"] = (std::string) mINI::Instance()[SvcRegConfig::kPubIp];//8080;
	jBody["contextPath"] = (std::string)mINI::Instance()[SvcRegConfig::kContextPath];//"/onecity/cc/vp/media";
 
	jBody["runnerId"] = g_sRunnerID;// (std::string)mINI::Instance()[SvcRegConfig::kRunnerId];//"1122333";
#ifndef WIN32
	jBody["cpuSize"] = os_get_logical_cores(); 
	jBody["storageSize"] = ceil(os_get_sys_total_size() / 1024.0);
	jBody["curDirFreeDiskSize"] = std::to_string(os_get_free_space(exeDir().c_str())) ;
	jBody["diskSize"] = std::to_string(os_get_total_space(exeDir().c_str()));

#endif
	jRoot["body"] = jBody;
	return jRoot;
}
//NATS_MSG_TYPE   GetNatsTypeOfTopic(std::string sUrl)
std::string GetTopicOfHookKey(std::string sHookKey)
{
	if(WIN_DEBUG_TRACE_SOURCE)/*win Debug for trace raw source code ,so will not use nats */
		return "";
	if (sHookKey != Hook::kOnServerStarted)
	{
		if (!atoi(mINI::Instance()[PlayBack::kUseNatsHook].c_str()))
			return "";
	}
	std::map<const std::string, std::string> hookNatsMap;
	hookNatsMap[Hook::kOnServerStarted]		= NATS_TOPIC_SERVER_STARTED; 
	hookNatsMap[Hook::kOnPlay]				= NATS_TOPIC_ON_PLAY;
	hookNatsMap[Hook::kOnStreamChanged]		= NATS_TOPIC_STREAM_CHANGE;
	hookNatsMap[Hook::kOnStreamNoneReader]	= NATS_TOPIC_STREAM_NO_READER;
	hookNatsMap[Hook::kOnStreamNotFound]	= NATS_TOPIC_STREAM_NOT_FOUND;
	hookNatsMap[Hook::kOnFlowReport]	    = NATS_TOPIC_FLOW_REPORT;

	hookNatsMap[Hook::kOnPublish]			= NATS_TOPIC_PUBLISH;
	hookNatsMap[Hook::kTimeoutSec]			= NATS_TOPIC_TIMEOUTSEC;
	hookNatsMap[Hook::kOnRtspRealm]			= NATS_TOPIC_RTSP_REALM;
	hookNatsMap[Hook::kOnRtspAuth]			= NATS_TOPIC_RTSP_AUTH;
	hookNatsMap[Hook::kOnRecordMp4]			= NATS_TOPIC_RECORD_MP4;
	hookNatsMap[Hook::kOnRecordTs]			= NATS_TOPIC_RECORD_TS;
	hookNatsMap[Hook::kOnShellLogin]		= NATS_TOPIC_SHELL_LOGIN;
	hookNatsMap[Hook::kOnHttpAccess]		= NATS_TOPIC_HTTP_ACCESS;
	hookNatsMap[Hook::kAdminParams]			= NATS_TOPIC_ADMIN_PARAMS;
	
	bool bUseNats = true, bExcist = false;
	std::string sKey;
	for(auto  var : hookNatsMap)
	{
		if (sHookKey.find(var.first) != -1)
		{
			sKey = var.second;
			bExcist = true;
			break;
		}
	}
	if (bExcist)
	{
		GET_CONFIG(string, serviceId, SvcRegConfig::kServiceId);
		sKey.append(":" + serviceId);
	}
	return sKey;
}
