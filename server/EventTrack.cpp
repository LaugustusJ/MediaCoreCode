#include "EventTrack.h"
#include "NatsHook/NatsWrap.h"
#include "Util/logger.h"
#include "Util/util.h"
#if !defined(_WIN32)
#include <sys/time.h>
#endif
#include "Rtp/RtpProcess.h"
#include "Rtp/RtpSelector.h"
using namespace mediakit;

static std::string EVENT_TRACK_TOPIC = "sip_trace_log";
/*enum EVENT_TRACK_ID
{
	EVENT_TRACK_ID_NONE,
	EVENT_TRACK_ID_RECV_MEDIA_DATA,
	EVENT_TRACK_ID_PARSER_MEDIA_DATA,
	EVENT_TRACK_ID_REGIEST_HLS,
	EVENT_TRACK_ID_REGIEST_TS,
	EVENT_TRACK_ID_REGIEST_RTSP,
	EVENT_TRACK_ID_REGIEST_RTMP,
	EVENT_TRACK_ID_REGIEST_MP4,

	EVENT_TRACK_ID_DESTROY_HLS,
	EVENT_TRACK_ID_DESTROY_TS,
	EVENT_TRACK_ID_DESTROY_RTSP,
	EVENT_TRACK_ID_DESTROY_RTMP,
	EVENT_TRACK_ID_DESTROY_MP4,

 
	EVENT_TRACK_ID_NONE_READER,

	EVENT_TRACK_ID_NONE_READER,
	EVENT_TRACK_ID_RTP_LOST,
	EVENT_TRACK_ID_NONE_READER,
	EVENT_TRACK_ID_NONE_READER,

};*/
static std::map<std::string, std::string> Id2Subject = 
{
	{"", ""},
	{"M0000", "收到流事件"},
	{"M0100", "解析流状态事件"},
	{"M0101", "RTMP注册事件"},

	 



	{"M0200", "RTMP销毁事件"},
	{"M0201", "无人观看事件"},
	//{"M0202", "rtp丢失事件"},
	{"M0203", "PS解析失败事件"},
	{"M0204", "rtp丢包率统计事件"},
	//{"M0205", "PS解析超时事件"},
	{"M0300", "启动ffmpeg进程事件"},
	{"M0301", "ffmpeg推流成功事件"},
	{"M0302", "ffmpeg推流失败事件"},
	{"M0400", "UDP端口段全部占用事件"}
};


static inline std::string getTimeStamp()
{
	
#if defined(_WIN32)
	struct timeval tv;
	toolkit::gettimeofday(&tv, nullptr);
	auto tm = toolkit::getLocalTime(tv.tv_sec);
#else
	struct timeval tv;
	gettimeofday(&tv, nullptr);
	auto tm = toolkit::getLocalTime(tv.tv_sec);
#endif
	
	char buf[128];
	snprintf(buf, sizeof(buf), "%d-%02d-%02d %02d:%02d:%02d.%03d",
		1900 + tm.tm_year,
		1 + tm.tm_mon,
		tm.tm_mday,
		tm.tm_hour,
		tm.tm_min,
		tm.tm_sec,
		(int)(tv.tv_usec / 1000));

	std::string timestampBuf(buf);
	return timestampBuf;
}


static bool needsNodeNo(const std::string &id) 
{
	return id == "M0000" || id == "M0101";
}

static Json::Value MakeWrapJson(const std::string &id, const EventDetail &detail, const std::string& topic) 
{
	Json::Value jsonRet, body;
	jsonRet["head"] = GetNatsJsonHead(NATS_MSG_TYPE_NOTIFY, topic);

	if (needsNodeNo(id))
		body["nodeNo"] = id;
	else
		body["nodeNo"] = "";

	body["subject"] = Id2Subject[id];
	body["time"] = getTimeStamp();
	std::string streamId, sCallID;
	for (auto data : detail) 
	{
		body[data.first] = data.second;
		if (data.first == "stream") 
		{
			streamId = data.second;
		}
		if (data.first == "callid")
		{
			sCallID = data.second;
		}
	}

	{
		if (body.isMember("callid"))
		{
			std::string sCallID = body["callid"].asString();
		}
		if (sCallID.length() == 0)
		{
			RtpProcess::Ptr rtpProcessPtr = RtpSelector::Instance().getProcess(streamId, false);
			if (rtpProcessPtr && rtpProcessPtr->GetAppLayerDataHelper())//
			{
				_tagSipInviteInfo inviteInfo;
				rtpProcessPtr->GetAppLayerDataHelper()->GetApplayerData(APPLAYER_DATA_PID_SIPINVITE_INFO, &inviteInfo);
				body["playType"] = inviteInfo.sType;
				body["callId"] = inviteInfo.sCallId;
				body["deviceId"] = inviteInfo.sDeviceID;
				body["channelId"] = inviteInfo.sChannelID;
				body["deviceName"] = inviteInfo.sChannelName;
				body["inviteStream"] = inviteInfo.sSSRCInvite_Hex;

			}
		}
		 
		 
		if(streamId.length()==0)
		{
			InfoL << "stream info not found with streamId: " + streamId;
		}
	}

	jsonRet["body"] = body;
	return jsonRet;
}

void EventTrack::do_send_event(const std::string &id, const EventDetail &detail)
{
	auto const iter = detail.find("stream");
	if (iter == detail.end() || iter->second.empty())
	{
		WarnL << "no stream info , do not send event";
		return ;
	}
	Json::Value jsonWrap = MakeWrapJson(id, detail, EVENT_TRACK_TOPIC);

	if (!jsonWrap["body"].isMember("callId"))
	{
		WarnL << "no callId , do not send event";
		return;
	}

	std::string sValue = jsonWrap.toStyledString();
	CNatsWrap::GetInstance()->PublishMessage(EVENT_TRACK_TOPIC, (char*)sValue.c_str());
}
