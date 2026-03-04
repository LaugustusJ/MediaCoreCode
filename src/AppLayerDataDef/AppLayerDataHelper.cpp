#include "AppLayerDataHelper.h"
#include "SipInviteInfo.h"
#include "Util/NoticeCenter.h"
#include "Common/config.h"
#include"Http/strCoding.h"
using namespace toolkit;
using namespace mediakit;
using  namespace Broadcast;

static _tagAppLayerDataPIDDescribe  s_AppLayerPIDDescribArr[] =
{
{APPLAYER_DATA_PID_SIPINVITE_INFO," (sipInviteInfo)"	, " (sipInviteInfo)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID,"(sip call ID)","(sip 呼叫ID)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID," (dev ID)"	, " (设备ID) "},
{APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID,	" (channel ID)"	, "( 通道ID) "},
{APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_NAME," (dev name)"	, " (设备名称 )"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_NAME,	" (channel name)"	, " (通道名称)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_TIME	,	"( invite time) "	, "(邀请时间)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_REASON	,	"(call reason  0 normal call ,1 preload)"	, "(呼叫原因  0正常呼叫 1 预加载)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_TYPE		,	"(call type live download playback audio_talk )"	, "(呼叫类型 直播 回放 下载还是 对讲)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_HOOK_STREAM_ID,	"(stream id)"	, "(流ID)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_ENCODE,	"(bReEncode)"	, "(是否需要重新编码)"} ,
{APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4		,	"(bRecordMp4)"	, "(是否需要录制mp4)"} ,
{APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_SSRC_HEX			,	"(ssrc 16 Hex)"	, "(呼叫SSRC 16进制字符串)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_NONE_READER_DELAY_TIME		,	"(none reader delay time)"	, "(无人观看延时)"} ,
{APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_TIME_LEN			,	"(mp4 record time )"	, "(MP4文件录制时长)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_REASON			,	"(mp4 record reason )"	, "(MP4文件录制原因)"},
 

 

{APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_START_TIME		,	"(start time )"	, "(开始录制时间)"} ,
{APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_END_TIME			,	"(end  time )"	, "(结束录制时间)"},
{APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_ID			,	"(recordID )"	, "(文件录制ID)"}
};
std::string  GetDescribOfAppLayerDataPID(int nPID , int  nLauguage)
{
	int nSize = sizeof(s_AppLayerPIDDescribArr) / sizeof(s_AppLayerPIDDescribArr[0]);
	for (int i = 0; i < nSize; i++)
	{
		if (s_AppLayerPIDDescribArr[i].nPID == nPID)
		{
			if (nLauguage == 0)
				return s_AppLayerPIDDescribArr[i].m_strEng;
			else
			{
				s_AppLayerPIDDescribArr[i].m_strChinise;


#ifdef WIN32
				return strCoding::GB2312ToUTF8(s_AppLayerPIDDescribArr[i].m_strChinise);
#else
				return s_AppLayerPIDDescribArr[i].m_strChinise;
#endif
			}


		}
	}
	return "";
}
std::shared_ptr<IAppLayerDataHelper> CreateAppLayerDataHelper()
{

	std::shared_ptr<CAppLayerDataHelper> ptrChild = std::make_shared<CAppLayerDataHelper>();

	std::shared_ptr<IAppLayerDataHelper> ptr=  ptrChild;
	return ptr;
}
CAppLayerDataHelper::CAppLayerDataHelper()
{
	DebugL;
 }
CAppLayerDataHelper::~CAppLayerDataHelper()
{
	DebugL;
	std::lock_guard<std::recursive_mutex> lock(m_DataMutex);
	if (m_ExtraData.m_AppLayDataMap.find(APPLAYER_DATA_PID_SIPINVITE_INFO) != m_ExtraData.m_AppLayDataMap.end())
	{
		void* pData = m_ExtraData.m_AppLayDataMap[APPLAYER_DATA_PID_SIPINVITE_INFO];
		if (pData)
		{
			_tagSipInviteInfo *pInfo = (_tagSipInviteInfo*)pData;

			InfoL << "释放应用层数据结构" << pInfo->sApiHookStreamID << " callid " << pInfo->sCallId;
			delete pInfo;
		}
	}
	m_ExtraData.m_AppLayDataMap.clear();
}
bool  CAppLayerDataHelper::AutoInitializeApplyayerData()
{
	_tagSipInviteInfo sipInviteInfo;
	std::string sSSRC = m_strStreamRtpSSRC;
	NoticeCenter::Instance().emitEvent(Broadcast::kBroadcast_ConsumeSipInviteInfo, sSSRC, sipInviteInfo);
	if (sipInviteInfo.sApiHookStreamID.length())
	{
		_tagSipInviteInfo* pInfo = new _tagSipInviteInfo;
		*pInfo = sipInviteInfo;
		SetAppLayerData(APPLAYER_DATA_PID_SIPINVITE_INFO, pInfo);
		return true;
	}
	return false;
}
void CAppLayerDataHelper::GetApplayerData(int nKey, void* pAppLayerData)
{
    std::lock_guard<std::recursive_mutex> lock(m_DataMutex);
	void* pData = m_ExtraData.m_AppLayDataMap[APPLAYER_DATA_PID_SIPINVITE_INFO];
	if (pData)
	{
		*(_tagSipInviteInfo*)pAppLayerData = *(_tagSipInviteInfo*)pData;
	}
}
void CAppLayerDataHelper::SetAppLayerData(int nKeyPID, void*pAppLayerData)
{
	if (nKeyPID == APPLAYER_DATA_PID_SIPINVITE_INFO)
	{
        std::lock_guard<std::recursive_mutex> lock(m_DataMutex);
		m_ExtraData.m_AppLayDataMap[nKeyPID] = pAppLayerData;
	}
}
long long   CAppLayerDataHelper::GetPropertyValueAsInt(int nPID)
{
	_tagSipInviteInfo sipInviteInfo;
	std::string sStreamID;
	{
	std::lock_guard<std::recursive_mutex> lock(m_DataMutex);
	if (m_ExtraData.m_AppLayDataMap.find(APPLAYER_DATA_PID_SIPINVITE_INFO) != m_ExtraData.m_AppLayDataMap.end())
	{
		void* pData = m_ExtraData.m_AppLayDataMap[APPLAYER_DATA_PID_SIPINVITE_INFO];
		if (pData)
		{
			sipInviteInfo = *(_tagSipInviteInfo*)pData;
			sStreamID = sipInviteInfo.sApiHookStreamID;
		}
	}
	}

	long long llRet = 0;
	if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_TIME)
	{
		llRet = sipInviteInfo.llLastUpdateTime;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_TIME_MS)
	{
		llRet = sipInviteInfo.llLastUpdateTimeMs;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_REASON)
	{
		 llRet = sipInviteInfo.callReason;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_ENCODE)
	{
		 llRet = sipInviteInfo.m_bEncode?1:0;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4)
	{
		 llRet = sipInviteInfo.bRecordVideo ? 1 : 0;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_NONE_READER_DELAY_TIME)
	{
		 llRet = sipInviteInfo.nNoReaderDelayTime>=10000 ? sipInviteInfo.nNoReaderDelayTime : 18000;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_TIME_LEN)
	{
		 llRet = sipInviteInfo.nRecordSecond>=60 ? sipInviteInfo.nRecordSecond : 60;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_REASON)
	{
		 llRet = sipInviteInfo.eRecrodReason;
	}
	else
	 {
		 InfoL << " stream id " << sStreamID << "GetPropertyValueAsInt PID " << nPID << " not support ";

	 }
	 InfoL << " stream id " << sStreamID << "GetPropertyValueAsInt PID "<< nPID<< "describe " << GetDescribOfAppLayerDataPID(nPID) << " ret " << llRet;
	return llRet;
}
std::string  CAppLayerDataHelper::GetPropertyValueAsString(int nPID)
{
	_tagSipInviteInfo sipInviteInfo;
   	std::string sStreamID;
	{
	std::lock_guard<std::recursive_mutex> lock(m_DataMutex);
	if (m_ExtraData.m_AppLayDataMap.find(APPLAYER_DATA_PID_SIPINVITE_INFO) != m_ExtraData.m_AppLayDataMap.end())
	{
		void* pData = m_ExtraData.m_AppLayDataMap[APPLAYER_DATA_PID_SIPINVITE_INFO];
		if (pData)
		{
			sipInviteInfo = *(_tagSipInviteInfo*)pData;
			sStreamID = sipInviteInfo.sApiHookStreamID;
		}
	}
	}
	std::string sRet;
	if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID)
	{
		sRet =  sipInviteInfo.sCallId;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID)
	{
		sRet = sipInviteInfo.sDeviceID;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID)
	{
		sRet = sipInviteInfo.sChannelID;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_NAME)
	{
		sRet = sipInviteInfo.sDevName;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_NAME)
	{
		sRet = sipInviteInfo.sChannelName;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_TYPE)
	{
		sRet = sipInviteInfo.sType;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_HOOK_STREAM_ID)
	{
		sRet = sipInviteInfo.sApiHookStreamID;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_SSRC_HEX)
	{
		sRet = sipInviteInfo.sSSRCInvite_Hex;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_START_TIME)
	{
		sRet = sipInviteInfo.recordInfo.sStartTime;

	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_END_TIME)
	{
		sRet = sipInviteInfo.recordInfo.sEndTime;
	}
	else if (nPID == APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_ID)
	{
		sRet = sipInviteInfo.recordInfo.sRecordId;
	}



 



	else {
		InfoL << " stream id " << sStreamID << "GetPropertyValueAsString PID " << nPID << " not support "  ;

	}
	InfoL << " stream id " << sStreamID << "GetPropertyValueAsString PID "  << nPID << "describe " << GetDescribOfAppLayerDataPID(nPID) << " ret " << sRet;
	return sRet;

}

   
bool CAppLayerDataHelper::SetProperty(int nPID, void* pData, int nSize)
{
	switch (nPID)
	{
	case APPLAYER_DATA_PID_STREAM_RTP_SSRC:
	{
		if (pData && nSize)
		{
			m_strStreamRtpSSRC = *(std::string*)pData;
		}
		return true;
	}
	}
	return false;
}
bool CAppLayerDataHelper::GetProperty(int nPID, void* pData, int nSize)
{
	return false;

}
bool CAppLayerDataHelper::GetPropertySize(int nPID, int* nSize)
{
	return false;

}    
 