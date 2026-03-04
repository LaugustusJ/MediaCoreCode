#pragma once
#include <string>
#include "../Util/TimeTicker.h"
using namespace std;
using namespace toolkit;
#include "../../../jsoncpp/json.h"
#define TOCKEN_ENCODE_KEY_XOR_AND     "OCMediaTeamGroup!@#)(^&*1948ujdasdTWLLFYZ(*&<MNBUDASDFLKJHGMNBH";
typedef struct  
{
	std::string m_sMediaBeginTime;
	std::string m_sMediaInvalideTimeLen;//单位 分钟
	std::string m_sMediaStreamId;//流ID 下发的SSRC
	std::string m_sMediaTokenType;//flv rtmp
	std::string m_sMediaAppType;// app type
	std::string m_sType;/*0 live 1 playback 2 download*/

}_tagMediaTokenJson;
enum E_MEDIA_REQ_TYPE
{
	E_MEDIA_REQ_TYPE_FLV=1,
	E_MEDIA_REQ_TYPE_WEBSOCKET_FLV = 2,

	E_MEDIA_REQ_TYPE_MP4 = 3,
	E_MEDIA_REQ_TYPE_WEBSOCKET_MP4 = 4,

	E_MEDIA_REQ_TYPE_HLS = 5,
	E_MEDIA_REQ_TYPE_WEBSOCKET_HLS = 6,

	E_MEDIA_REQ_TYPE_TS = 7,
	E_MEDIA_REQ_TYPE_WEBSOCKET_TS = 8,

	E_MEDIA_REQ_TYPE_RTMP = 9,
	E_MEDIA_REQ_TYPE_RTSP = 10,

	E_MEDIA_REQ_TYPE_WEBRTC = 11,

};
#define STR_MEDIA_BEGIN_TIME  "mediaBeginTime"
#define STR_MEDIA_CHANNEL_ID  "channelID"
#define STR_MEDIA_DEVIVE_ID   "deviceID"
#define STR_MEDIA_STREAM_ID  "mediaStramID"
#define STR_MEDIA_VALID_TIME  "mediaInvalideTimeLen"
#define STR_MEDIA_TOKEN_TYPE  "mediaTockenType"
class CMediaTokenCheck
{
public:
	CMediaTokenCheck();
	virtual ~CMediaTokenCheck();
	void SetMediaSessionTokenValue(char *pData, int nLen);
	void SetMediaSessionTokenValue(std::string sData);

	bool IsValideMediaTypeReq(E_MEDIA_REQ_TYPE type);
	bool IsValideMediaTypeReq(std::string sType="flv");
	bool ISValideToken();
	unsigned long DoCheckMediaSessionWork();
	bool IsOverLimiteTime();
	std::string GetMediaStreamID();
	std::string GetDeviceID();
	std::string GetChannelID();

	std::string GetMediaBeginTime();
	std::string GetMediaValideTime();
	std::string GetMediaTypeInToken();

protected:
	std::string GetMediaSessionTokenValue();
	std::string m_sMediaSessionTokenValue;
	Json::Reader m_jsonParser;
	Json::Value  m_jsonRoot;
	Ticker _ticker;
	long long m_llBeginTime = 0;
	long long m_llTimeValideValue = 0;
};

