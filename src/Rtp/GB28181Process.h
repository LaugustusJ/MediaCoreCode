/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_GB28181ROCESS_H
#define CMICT_MEDIAKIT_GB28181ROCESS_H

#if defined(ENABLE_RTPPROXY)

#include "Decoder.h"
#include "ProcessInterface.h"
#include "Rtsp/RtpCodec.h"
#include "Rtsp/RtpReceiver.h"
#include "Http/HttpRequestSplitter.h"

namespace mediakit{

class RtpReceiverImp;
class GB28181Process : public ProcessInterface,public IRtpLostSink{
public:
    typedef std::shared_ptr<GB28181Process> Ptr;
    GB28181Process(const MediaInfo &media_info, MediaSinkInterface *sink);
    ~GB28181Process() override;

    /**
     * 输入rtp
     * @param data rtp数据指针
     * @param data_len rtp数据长度
     * @return 是否解析成功
     */
    bool inputRtp(bool, const char *data, size_t data_len) override;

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
    DecoderImp::Ptr _decoder;
    MediaSinkInterface *_interface;
    std::shared_ptr<FILE> _save_file_ps;
    std::unordered_map<uint8_t, std::shared_ptr<RtpCodec> > _rtp_decoder;
    std::unordered_map<uint8_t, std::shared_ptr<RtpReceiverImp> > _rtp_receiver;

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
};

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_GB28181ROCESS_H
