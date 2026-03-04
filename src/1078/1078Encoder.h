/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078ECODER_H
#define CMICT_MEDIAKIT_1078ECODER_H

#if defined(ENABLE_1078)


#include "Common/MediaSink.h"
#include "Common/Stamp.h"
#include "Extension/CommonRtp.h"
#include"1078ProtocolDef.h"
//按2016标准推流
namespace mediakit{

class C1078EncoderImp : public MediaSinkInterface{
public:
    C1078EncoderImp(uint32_t ssrc, uint8_t payload_type = 96, bool sendAudio = true);
    ~C1078EncoderImp() override;

    /**
     * 添加音视频轨道
     */
    bool addTrack(const Track::Ptr &track) override;


    /**
     * 重置音视频轨道
     */
    void resetTracks() override;

    /**
     * 输入帧数据
     */
    bool inputFrame(const Frame::Ptr &frame) override;

protected:
    //rtp打包后回调
    virtual void onjtt1078Data(toolkit::Buffer::Ptr rtp, bool is_key = false) {};
private:
    RtpCodec::Ptr createRtpEncoder(const Track::Ptr &track);
    Track::Ptr  m_videoTrackPtr = nullptr;
    Track::Ptr  m_audioTrackPtr = nullptr;

    uint32_t _ssrc;
    uint8_t _payload_type;
    bool _sendAudio;
    RtpCodec::Ptr _rtp_encoder;
    unsigned short m_usSeq = 0;//采用音频和视频共享seq方式
    long long m_llTime = 0;
    std::string m_sSimID;
    int  m_nChannel;
};

}//namespace mediakit

#endif //ENABLE_RTPPROXY
#endif //CMICT_MEDIAKIT_RAWENCODER_H
