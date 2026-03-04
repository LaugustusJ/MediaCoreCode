#include "NatsMsgToHttpMsg.h"


 
_tagNatsMsgBase::_tagNatsMsgBase()
{
	/*jsonHead["version"] = (std::string)mINI::Instance()[SvcRegConfig::kVersion];//"dev-1";
	jHead["msgType"] = (std::string)mINI::Instance()[SvcRegConfig::kMsgType];//"1";
	jHead["traceId"] = (std::string)mINI::Instance()[SvcRegConfig::kTraceId];//"xxxxx01";
	jsonHead["spanId"] = (std::string)mINI::Instance()[SvcRegConfig::kSpanId];//"xxxxx02";
	jsonHead["sndDatetime"] = (std::string)_ticker.returnFormatDate();
	jsonHead["sndSysGroup"] = (std::string)mINI::Instance()[SvcRegConfig::kSndSysGroup];//"media";



	jsonHead["sndSysId"] = (std::string)mINI::Instance()[SvcRegConfig::kSndSysId];//"media";
	jsonHead["sndSysName"] = (std::string)mINI::Instance()[SvcRegConfig::kSndSysName];//"媒体服务";
	jsonHead["sndAddress"] = (std::string)mINI::Instance()[SvcRegConfig::kSndAddress];//"10.129.91.40";
	jsonHead["sndPort"] = (int)mINI::Instance()[SvcRegConfig::kSndPort];//8080;
	jHead["rcvSysGroup"] = (std::string)mINI::Instance()[SvcRegConfig::kRcvSysGroup];//"media";
	jHead["topic"] = (std::string)mINI::Instance()[SvcRegConfig::kTopic];//"service-register";
	jHead["replyTo"] = (std::string)mINI::Instance()[SvcRegConfig::kReplyTo];//"replyToGroup01";
	jRoot["head"] = jHead;
	jBody["group"] = (std::string)mINI::Instance()[SvcRegConfig::kGroup];//"media";
	jBody["serviceId"] = (std::string)mINI::Instance()[SvcRegConfig::kServiceId];//"media";
	jBody["serviceName"] = (std::string)mINI::Instance()[SvcRegConfig::kServiceName];//"媒体服务";
	jBody["ip"] = (std::string)mINI::Instance()[SvcRegConfig::kIp];//"10.129.91.40";
	jBody["port"] = (int)mINI::Instance()[SvcRegConfig::kPort];//8080;
	jBody["contextPath"] = (std::string)mINI::Instance()[SvcRegConfig::kContextPath];//"/onecity/cc/vp/media";
	jBody["runnerId"] = (std::string)mINI::Instance()[SvcRegConfig::kRunnerId];//"1122333";
	jRoot["body"] = jBody;*/
}
_tagNatsMsgBase ::~_tagNatsMsgBase()
{

}
std::string _tagNatsMsgBase::ToString()
{
	return "";
}