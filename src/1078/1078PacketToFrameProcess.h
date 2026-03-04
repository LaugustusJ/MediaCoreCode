/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078PACKET_TO_FRAME_H
#define CMICT_MEDIAKIT_1078PACKET_TO_FRAME_H

#if defined(ENABLE_1078)


#include "1078ProcessInterface.h"
#include "Rtsp/RtpCodec.h"
#include "Rtsp/RtpReceiver.h"
#include "Http/HttpRequestSplitter.h"
#include "1078ProtocolDef.h"
namespace mediakit{

 
/// <summary>
///  1078 音视频序列号有两种情况 一种是共享的 一种是单独的////////////////
/// </summary>
class C1078OPacketToFrameProcess : public C1078ProcessInterface,public IRtpLostSink{
public:
    typedef std::shared_ptr<C1078OPacketToFrameProcess> Ptr;
    C1078OPacketToFrameProcess(const MediaInfo &media_info, MediaSinkInterface *sink);
    ~C1078OPacketToFrameProcess() override;

    /**
     * 输入rtp
     * @param data rtp数据指针
     * @param data_len rtp数据长度
     * @return 是否解析成功
     */
    bool inputJtt1078MediaData(bool, const char *data, size_t data_len) override;

    float getLostRate() override { return m_fLostRate; }
    float getErrorSeqRate() override  { return m_fErrorSeqRate; }
    int getSpeed() override { return m_RtpSpeed.getSpeed(); }

protected:
    void onRtpSorted(RtpPacket::Ptr rtp);
    void onRtpBeforeSorted(const RtpPacket::Ptr& rtp);

private:
    void onRtpDecode(const Frame::Ptr &frame);
public:
	void OnRtpLost(unsigned short usSeqFrom, unsigned short usSeqTo);
private:
    MediaInfo _media_info;
 
    MediaSinkInterface *_interface;
    std::shared_ptr<FILE> _save_file_ps;
 

	std::shared_ptr<Timer> _timer;

    //---丢包率、乱序率计算
    float m_fLostRate = 0.0F;
    float m_fErrorSeqRate = 0.0F;
    std::atomic<uint64_t> m_llDurationRtpLostCount{ 0L };
    std::atomic<uint64_t> m_llDurationRtpErrorSeqCount{ 0L };
    std::atomic<uint64_t> m_llDurationRtpTotalCount{ 0L };
    uint64_t m_llLastRtpSeq = 0;
    //RTP码率
    BytesSpeed m_RtpSpeed;

    void                         SplitterJt1078CacheBuffer();
    void                         SplitterJt1078CacheBuffer2019();
    int                          Find1078HeadFromCacheBuffer(unsigned char* pData, int nLength);
    int                          ProcessNetData();
protected:
    int                          nRecvChannels, nRecvSampleRate;
    int                          nRecvRtpPacketCount;
    int                          nMaxRtpLength;

    unsigned char*               m_p1078VideoFrameBuffer=nullptr;
    int                          m_n1078VideoFrameBufferLength=0;
    unsigned short               m_nPayloadSize = 0;
 
    int                          m_n1078CacheBufferLength = 0;
    int                          m_nVideoPT = -1;
    int                          m_nAudioPT = -1;
   
    int                          m_nDealedDataLength = 0;//已经处理的数据长度
    int                          m_nFind1078FlagPos;//查找到的1078标志头位置 
    int                          m_n1078NewPosition;//查找到的1078标志头位置后重新计算位置



    std::mutex              m_netDataLock;
    unsigned char* m_pNetDataCacheBuffer=nullptr; //网络数据缓存
    int                     m_netDataCacheLength;//网络数据缓存大小
    int                     m_nNetStart, m_nNetEnd; //网络数据起始位置\结束位置
    int                     m_MaxNetDataCacheCount;
    unsigned char           m_rtpHeadOfTCP[4];
    unsigned short          m_nRtpLength;
public:  FILE* m_pFIleSave=nullptr;
protected:
    FrameMerger _merger{ FrameMerger::none };
    bool m_bAddVideoTrack = false;
    bool m_bAddAudioTrack = false;
    bool m_bNoticed = false;
    toolkit::Ticker _ticker;
    void CheakAddAllTrack();
};

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_GB28181ROCESS_H
