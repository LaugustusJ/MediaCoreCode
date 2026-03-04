/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#if defined(ENABLE_RTPPROXY)
#include "GB28181Process.h"
#include "Extension/CommonRtp.h"
#include "Extension/Factory.h"
#include "Extension/G711.h"
#include "Extension/H264Rtp.h"
#include "Extension/H265.h"
#include "Extension/Opus.h"
#include "Http/HttpTSPlayer.h"
#include "Util/File.h"
#include <cmath>

using namespace std;
using namespace toolkit;

long long g_llReceiveRtpBytes = 0;

namespace mediakit {

//判断是否为ts负载
static inline bool checkTS(const uint8_t *packet, size_t bytes) {
    return bytes % TS_PACKET_SIZE == 0 && packet[0] == TS_SYNC_BYTE;
}

class RtpReceiverImp : public RtpTrackImp {
public:
    using Ptr = std::shared_ptr<RtpReceiverImp>;

    RtpReceiverImp(int sample_rate, RtpTrackImp::OnSorted cb, RtpTrackImp::BeforeSorted cb_before = nullptr) {
        _sample_rate = sample_rate;
        setOnSorted(std::move(cb));
        setBeforeSorted(std::move(cb_before));
        //GB28181推流不支持ntp时间戳
        setNtpStamp(0, 0);
    }

    ~RtpReceiverImp() override = default;

    bool inputRtp(TrackType type, uint8_t *ptr, size_t len){
        return RtpTrack::inputRtp(type, _sample_rate, ptr, len).operator bool();
    }

private:
    int _sample_rate;
};

///////////////////////////////////////////////////////////////////////////////////////////

GB28181Process::GB28181Process(const MediaInfo &media_info, MediaSinkInterface *sink) {
    assert(sink);
    _media_info = media_info;
    _interface = sink;

	_timer = std::make_shared<Timer>(180.0F, [&]() {

        // 乱序率
        m_fErrorSeqRate = m_llDurationRtpTotalCount.load() ? (float)m_llDurationRtpErrorSeqCount.load() / (float)m_llDurationRtpTotalCount.load() : 0.0;
        m_fErrorSeqRate = std::round(m_fErrorSeqRate * 10000) / 10000;

        // 丢包率
        m_fLostRate = m_llDurationRtpTotalCount.load() ? (float)m_llDurationRtpLostCount.load() / (float)m_llDurationRtpTotalCount.load() : 0.0;
        m_fLostRate = std::round(m_fLostRate * 10000) / 10000;

        InfoL << "streamID: " << _media_info._streamid \
            << ", m_llDurationRtpLostCount: " << m_llDurationRtpLostCount.load() \
            << ", m_llDurationRtpTotalCount: " << m_llDurationRtpTotalCount.load() \
            << ", lose rate: " << m_fLostRate \
            << ", m_llDurationRtpErrorSeqCount: " << m_llDurationRtpErrorSeqCount.load() \
            << ", error seq rate: " << m_fErrorSeqRate;
		//NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastRtpLostRate, _media_info, m_fLostRate);
        NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastStreamInfoReport, _media_info);

        m_llDurationRtpTotalCount = 0L;
        m_llDurationRtpLostCount = 0L;
        m_llDurationRtpErrorSeqCount = 0L;

		return true;
	}, nullptr);

}

GB28181Process::~GB28181Process() {}

void GB28181Process::onRtpSorted(RtpPacket::Ptr rtp) {
    _rtp_decoder[rtp->getHeader()->pt]->inputRtp(rtp, false);
}

void GB28181Process::onRtpBeforeSorted(const RtpPacket::Ptr& rtp) {
    m_llDurationRtpTotalCount++;

	uint32_t seq = rtp->getSeq();

    if (m_llLastRtpSeq >= seq) {
        if (m_llLastRtpSeq - seq < 65000) {    // 过滤回绕
            m_llDurationRtpErrorSeqCount++;
        }
    }

    m_llLastRtpSeq = seq;
}

bool GB28181Process::inputRtp(bool, const char *data, size_t data_len) {
    GET_CONFIG(uint32_t, h264_pt, RtpProxy::kH264PT);
    GET_CONFIG(uint32_t, h265_pt, RtpProxy::kH265PT);
    GET_CONFIG(uint32_t, ps_pt, RtpProxy::kPSPT);
    GET_CONFIG(uint32_t, ts_pt, RtpProxy::kTSPT);
    GET_CONFIG(uint32_t, opus_pt, RtpProxy::kOpusPT);
    GET_CONFIG(uint32_t, g711u_pt, RtpProxy::kG711UPT);
    GET_CONFIG(uint32_t, g711a_pt, RtpProxy::kG711APT);

    RtpHeader *header = (RtpHeader *)data;
    auto pt = header->pt;
    auto &ref = _rtp_receiver[pt];
    if (!ref) {
        if (_rtp_receiver.size() > 2) {
            //防止pt类型太多导致内存溢出
            InfoL << " all pt is";
            for (auto pair : _rtp_receiver)
            {
                InfoL << "stream  "<< _media_info._streamid<<"  payload type too much   pt type   " << pair.first;
            }
            throw std::invalid_argument("rtp pt类型不得超过2种!");
        }
        if (pt == opus_pt) {
            // opus负载
            ref = std::make_shared<RtpReceiverImp>(48000, [this](RtpPacket::Ptr rtp) { onRtpSorted(std::move(rtp)); });

            auto track = std::make_shared<OpusTrack>();
            _interface->addTrack(track);
            _rtp_decoder[pt] = Factory::getRtpDecoderByTrack(track);
        } else if (pt == h265_pt) {
            // H265负载
            ref = std::make_shared<RtpReceiverImp>(90000, [this](RtpPacket::Ptr rtp) { onRtpSorted(std::move(rtp)); });

            auto track = std::make_shared<H265Track>();
            _interface->addTrack(track);
            _rtp_decoder[pt] = Factory::getRtpDecoderByTrack(track);
        } else if (pt == h264_pt) {
            // H264负载
            ref = std::make_shared<RtpReceiverImp>(90000, [this](RtpPacket::Ptr rtp) { onRtpSorted(std::move(rtp)); });

            auto track = std::make_shared<H264Track>();
            _interface->addTrack(track);
            _rtp_decoder[pt] = Factory::getRtpDecoderByTrack(track);
        }
		else if (pt == g711u_pt || pt == g711a_pt)
		{
            // CodecG711U
            // CodecG711A
            ref = std::make_shared<RtpReceiverImp>(8000, [this](RtpPacket::Ptr rtp) { onRtpSorted(std::move(rtp)); });
	          unsigned int unRtpSSRC = header->ssrc;

            auto track = std::make_shared<G711Track>(pt == g711u_pt ? CodecG711U : CodecG711A, 8000, 1, 16);
            _interface->addTrack(track);
            _rtp_decoder[pt] = Factory::getRtpDecoderByTrack(track);
        } 
		else
		{
            if (pt != ts_pt && pt != ps_pt)
			{
                WarnL << "rtp payload type未识别(" << (int)pt << "),已按ts或ps负载处理";
            }

            ref = std::make_shared<RtpReceiverImp>(90000, [this](RtpPacket::Ptr rtp) { onRtpSorted(std::move(rtp)); }, [this](const RtpPacket::Ptr &rtp) { onRtpBeforeSorted(rtp); });

            // ts或ps负载
            _rtp_decoder[pt] = std::make_shared<CommonRtpDecoder>(CodecInvalid, 32 * 1024);
            // 设置dump目录
            GET_CONFIG(string, dump_dir, RtpProxy::kDumpDir);
            if (!dump_dir.empty()) {
                auto save_path = File::absolutePath(_media_info._streamid + ".mp2", dump_dir);
                _save_file_ps.reset(File::create_file(save_path.data(), "wb"), [](FILE *fp) {
                    if (fp) {
                        fclose(fp);
                    }
                });
            }
			if (pt == ps_pt)
				_rtp_decoder[pt]->AddRtpLostSink(this);
        }

        //设置frame回调
        _rtp_decoder[pt]->addDelegate(std::make_shared<FrameWriterInterfaceHelper>([this](const Frame::Ptr &frame) {
            onRtpDecode(frame);
            return true;
        }));
    }

    m_RtpSpeed += data_len;
	g_llReceiveRtpBytes += data_len;
    return ref->inputRtp(TrackVideo, (unsigned char *) data, data_len);
}
void GB28181Process::OnRtpLost(unsigned short usSeqFrom, unsigned short usSeqTo)
{
	std::string sRealstreamid = _media_info._streamid;
	std::string ApiHookstreamid= _media_info._streamid;

    if (usSeqTo > usSeqFrom)
        m_llDurationRtpLostCount += usSeqTo - usSeqFrom - 1;

	InfoL << "recv rtp lost event from" << usSeqFrom << " to " << usSeqTo<< " streamid " << ApiHookstreamid;
	GET_CONFIG(int, nRtpLostReinitDecoder, General::kRtpLostReinitPsDecoder);
	if (nRtpLostReinitDecoder)
	{
		if (_decoder)
			_decoder->ReinitDecoder();
	}
}
void GB28181Process::onRtpDecode(const Frame::Ptr &frame) {
    if (frame->getCodecId() != CodecInvalid) {
        //这里不是ps或ts
        _interface->inputFrame(frame);
        return;
    }

    //这是TS或PS
    if (_save_file_ps) {
        fwrite(frame->data(), frame->size(), 1, _save_file_ps.get());
    }

    if (!_decoder) {
        //创建解码器
        if (checkTS((uint8_t *) frame->data(), frame->size())) {
            //猜测是ts负载
            InfoL << _media_info._streamid << " judged to be TS";
            _decoder = DecoderImp::createDecoder(DecoderImp::decoder_ts, _interface, _media_info._streamid);
        } else {
            //猜测是ps负载
            InfoL << _media_info._streamid << " judged to be PS";
            _decoder = DecoderImp::createDecoder(DecoderImp::decoder_ps, _interface, _media_info._streamid);
        }
    }

    if (_decoder) {
		//InfoL << "decoder input len " << frame->size();
        _decoder->input(reinterpret_cast<const uint8_t *>(frame->data()), frame->size());
    }
}

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
