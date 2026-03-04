#include "UnAuthorRtpDataDealer.h"
#include "SipInviteInfo.h"
#include "Util/NoticeCenter.h"
#include "Common/config.h"
#include "Rtsp/Rtsp.h"
#include "Rtp/RtpSelector.h"
#include"Network/sockutil.h"
using namespace toolkit;
using namespace mediakit;
using  namespace Broadcast;
namespace toolkit {
StatisticImp(CSSRCToAppLayerDataSuccNode);
}
 
CSSRCToAppLayerDataSuccNode::CSSRCToAppLayerDataSuccNode() {

}
CSSRCToAppLayerDataSuccNode ::~CSSRCToAppLayerDataSuccNode() {

}
 CUnAuthorRtpDataDealer :: CUnAuthorRtpDataDealer() {

}
CUnAuthorRtpDataDealer ::~CUnAuthorRtpDataDealer() {
     m_pAppLayerDataHelper = nullptr;
    m_SSRCConsumeAppLaerDataMap.clear();
 }
 bool CUnAuthorRtpDataDealer::alive() {
    GET_CONFIG(uint64_t, timeoutSec, RtpProxy::kTimeoutSec)
     if (_last_deal_rtp.elapsedTime() / 1000 < timeoutSec) {
        return true;
    }
    return false;
 }
 uint32_t getRtpStamp(const char *data, size_t len) {
    if (!isRtp(data, len)) {
        // 忽略非rtp数据
        return 0;
    }
    RtpHeader *header = (RtpHeader *)data;
     return ntohl(header->stamp);
 }
 UNAUTHOR_RTPDATA_DEALER_RESULT CUnAuthorRtpDataDealer ::DealRtpData(const char *data, size_t len, Socket::Ptr sock, sockaddr *pRemoteAddr)
 {
    if (!isRtp(data, len))
    {
        // 忽略非rtp数据
        return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;
    }
    uint32_t _ssrc = 0;

    RtpSelector::getSSRC(data, len, _ssrc);
        
    std::string sSSRC = printSSRC(_ssrc);

     PtrSSRCToAppLayerDataSuccNode &pNode = m_SSRCConsumeAppLaerDataMap[_ssrc];
    if (!pNode)
    {
        pNode = std::make_shared<CSSRCToAppLayerDataSuccNode>();
        _last_deal_rtp.resetTime();
        pNode->llLastRtpTime = getRtpStamp(data, len);
        pNode->llFirstTryMatchTime = time(nullptr);
    } 
     if (pNode)
     {
        if(pNode->llLastRtpTime != getRtpStamp(data, len))
            _last_deal_rtp.resetTime();
         if (pNode->bIsUnAuthorData) // 定时通知脏数据 
         {
             return TimerNotifyUnAuthorRtpEvent(  data,   len,  sock,  pRemoteAddr);
         }
         else
         {
             if (m_pAppLayerDataHelper)
             {

                 if (_ssrc != m_uMatchedSSRC)
                 {
                     pNode->bIsUnAuthorData = true;
                     return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;
                 }
                 else
                     return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;

             }
             else
             {
                     long long llTimeLast = pNode->llLastTryMatchTime;
                     if (time(nullptr) - llTimeLast < 2) {
                         return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;
                     }
                     pNode->llLastTryMatchTime = time(nullptr);
                 std::shared_ptr<IAppLayerDataHelper> pHelper = CreateAppLayerDataHelper();
                 std::string sSSRC = printSSRC(_ssrc);
                 pHelper->SetProperty(APPLAYER_DATA_PID_STREAM_RTP_SSRC, &sSSRC, sizeof(string *));
                 bool bInitAppLayerData = false;
                 bInitAppLayerData = pHelper->AutoInitializeApplyayerData();
                 if (bInitAppLayerData)
                 {
                     m_pAppLayerDataHelper = pHelper;
                     m_uMatchedSSRC = _ssrc;
                     InfoL << " ssrc 匹配流ID成功" << sSSRC << " streamid "
                           << pHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_HOOK_STREAM_ID) << sock->get_local_ip() << " port "
                           << sock->get_local_port() << " remote ip " << SockUtil::inet_ntoa((struct sockaddr *)pRemoteAddr) << " port "
                           << SockUtil::inet_port((struct sockaddr *)pRemoteAddr);
                     m_SSRCConsumeAppLaerDataMap.erase(_ssrc);
                     return UNAUTHOR_RTPDATA_DEALER_RESULT_MATCH_APPLAYER_DATA;

                 } 
                 else 
                 {

                     pHelper = nullptr;
                     InfoL << " ssrc 匹配流失败" << sSSRC << " 数据源 " << sock->get_local_ip() << " port " << sock->get_local_port() << " remote ip "
                           << SockUtil::inet_ntoa((struct sockaddr *)pRemoteAddr) << " port " << SockUtil::inet_port((struct sockaddr *)pRemoteAddr);
                     if (pNode->llLastTryMatchTime - pNode->llFirstTryMatchTime >6)
                     {
                         pNode->bIsUnAuthorData = true; // 超过6秒设定为脏数据
                         TimerNotifyUnAuthorRtpEvent(data, len, sock, pRemoteAddr);
                     }
                     return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;

                 }
             }

         }
     }
     return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;
    
 }
 void CUnAuthorRtpDataDealer ::UpdateDisMatchRtpDataInfo(uint32_t _ssrc)
 {

 }
 UNAUTHOR_RTPDATA_DEALER_RESULT CUnAuthorRtpDataDealer ::TimerNotifyUnAuthorRtpEvent(const char* data, size_t len, Socket::Ptr sock, sockaddr* pRemoteAddr)
 {
     uint32_t _ssrc = 0;
     if (!isRtp(data, len))
     {
         // 忽略非rtp数据
         return UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA;
     }
     RtpSelector::getSSRC(data, len, _ssrc);
     PtrSSRCToAppLayerDataSuccNode &pNode = m_SSRCConsumeAppLaerDataMap[_ssrc];
     if (pNode) {
         if (pNode->bIsUnAuthorData) // 定时通知脏数据
         {
             time_t timeNow = time(nullptr);
             if (timeNow - pNode->llLastNoticeEventTIme > 60) {

                 pNode->llLastNoticeEventTIme = timeNow;
                 InfoL << "收到脏数据 dirty data" << SockUtil::printIPPortAndSSRC(pRemoteAddr, _ssrc);
             }
             return UNAUTHOR_RTPDATA_DEALER_RESULT_UNAUTHORDATA;
         }
     }
     return UNAUTHOR_RTPDATA_DEALER_RESULT_UNAUTHORDATA;
 }