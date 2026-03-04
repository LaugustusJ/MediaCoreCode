#pragma once 
 #include "AppLayerDataHelper.h"
#include "Util/logger.h"
 #include "Util/TimeTicker.h"
#include "Network/Socket.h"
using namespace toolkit ;
// 这里怎么办才能和RtcpHelper 处理一致 
   enum UNAUTHOR_RTPDATA_DEALER_RESULT
{
    UNAUTHOR_RTPDATA_DEALER_RESULT_UNKOWN,
    UNAUTHOR_RTPDATA_DEALER_RESULT_UNAUTHORDATA,
    UNAUTHOR_RTPDATA_DEALER_RESULT_DISMATCH_APPLAYER_DATA,
    UNAUTHOR_RTPDATA_DEALER_RESULT_MATCH_APPLAYER_DATA,
    UNAUTHOR_RTPDATA_DEALER_RESULT_NOTIFY_EVENT,

 };
 class  CSSRCToAppLayerDataSuccNode
{
   public:
     CSSRCToAppLayerDataSuccNode();
       ~CSSRCToAppLayerDataSuccNode();
   public:
        uint32_t sSSRC=0;
        bool bSucc=false;
        long long llFirstTryMatchTime=0;
        long long llLastTryMatchTime=0;

        bool bIsUnAuthorData = false;
        int nTryMatchCount = 0;
        long long llLastNoticeEventTIme = 0;
         ObjectStatistic<CSSRCToAppLayerDataSuccNode> _statistic;
        long long llLastRtpTime = 0;
        

 };
class CUnAuthorRtpDataDealer
{

    public:
      CUnAuthorRtpDataDealer();
    ~ CUnAuthorRtpDataDealer();
      bool alive();
    UNAUTHOR_RTPDATA_DEALER_RESULT DealRtpData(const char *data, size_t len, Socket::Ptr sock=nullptr, sockaddr *pRemoteAddr=nullptr );
    std::shared_ptr<IAppLayerDataHelper> GetAppLayerDataHelper() { return m_pAppLayerDataHelper; }

        protected:
    void UpdateDisMatchRtpDataInfo(uint32_t _ssrc);
            UNAUTHOR_RTPDATA_DEALER_RESULT TimerNotifyUnAuthorRtpEvent(const char* data, size_t len, Socket::Ptr sock, sockaddr* pRemoteAddr);

protected:
    std::shared_ptr<IAppLayerDataHelper> m_pAppLayerDataHelper = nullptr;
  
    using PtrSSRCToAppLayerDataSuccNode = std::shared_ptr<CSSRCToAppLayerDataSuccNode>;
    std::map<uint32_t, PtrSSRCToAppLayerDataSuccNode> m_SSRCConsumeAppLaerDataMap;
    toolkit::Ticker _last_deal_rtp;
    uint32_t m_uMatchedSSRC = 0;
};