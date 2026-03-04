#pragma once
#include "../WebHook.h"
#define NATS_TOPIC_REGIST				"service-register"
#define NATS_TOPIC_ON_PLAY				"play"
#define NATS_TOPIC_STREAM_CHANGE		"stream_changed"
#define NATS_TOPIC_STREAM_NO_READER		"stream_none_reader"
#define NATS_TOPIC_STREAM_NOT_FOUND		"stream_not_found"
#define NATS_TOPIC_SERVER_STARTED		"server_started"
#define NATS_TOPIC_FLOW_REPORT			"flow_report"

#define NATS_TOPIC_TIMEOUTSEC			"timeoutSec"
#define NATS_TOPIC_PUBLISH				"publish"
#define NATS_TOPIC_RTSP_REALM			"rtsp_realm"
#define NATS_TOPIC_RTSP_AUTH			"rtsp_auth"
#define NATS_TOPIC_RECORD_MP4			"record_mp4"
#define NATS_TOPIC_RECORD_TS			"record_ts"
#define NATS_TOPIC_SHELL_LOGIN			"shell_login"
#define NATS_TOPIC_HTTP_ACCESS			"http_access"
#define NATS_TOPIC_ADMIN_PARAMS			"admin_params"
enum NATS_MSG_TYPE
{
	NATS_MSG_TYPE_INVALIDE = 0,
	NATS_MSG_TYPE_NOTIFY = 1,
	NATS_MSG_TYPE_REQUEST = 2,
	NATS_MSG_TYPE_CMD = 3 

};
 struct _tagNatsMsgBase 
 {
	 std::string sVersion;//  "version": "dev-1", // 发送方服务版本号
	 NATS_MSG_TYPE eNatsMsgType;//"msgType" : "1", // 消息类型，1：通知，2：请求，3：命令
	 std::string  sTraceID;		// "traceId" : "****", // 起始消息标识号
	 std::string  sSpanID;		// "spanId" : "****", // 发起消息标识号(唯一字符串UUID)
	 std::string  sSendDataTime;						   // "sndDatetime" : "2021-06-01 15:33:28", // 消息发起时间(唯一字符串UUID)
	 std::string  sSendSysGroup;						   // "sndSysGroup" : "cmict", // 发送方服务分组
	 std::string  sSendSysID;							   // "sndSysId" : "cmict****", // 发送方服务编号
	 std::string  sSendSysName;							   // "sndSysName" : "流媒体服务", // 发送方服务名称
	 std::string  sSendAdress;						   // "sndAddress" : "172.17.0.4", // 发送方服务IP
	 int        nPort;							   // "sndPort" : 18081, // 发送方服务端口
	 _tagNatsMsgBase();
	 virtual ~_tagNatsMsgBase();
	 Json::Value jsonHead;
	 Json::Value jsonBody;

virtual	 std::string ToString();
 };
 struct _tagRegNatsMsg:public _tagNatsMsgBase
 {
	 virtual	 std::string ToString();
 };
 struct _tagHookReqMsg :public _tagNatsMsgBase
 {
	 virtual	 std::string ToString();
 };
 struct _tagOnPlayHookReqMsg :public _tagHookReqMsg
 {
	 _tagOnPlayHookReqMsg();
	 virtual	 std::string ToString();
 };
 struct _tagStreamChangeHookReqMsg :public _tagHookReqMsg
 {
	 virtual	 std::string ToString();
 };
