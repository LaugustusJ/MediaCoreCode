/*
* Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
*
* This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
*
* Use of this source code is governed by MIT license that can be found in the
* LICENSE file in the root of the source tree. All contributing project authors
* may be found in the AUTHORS file in the root of the source tree.
*/

#include <math.h>
#include "Common/config.h"
#include "MultiMediaSourceMuxer.h"
#include "../Rtp/RtpSession.h"
#include"../Rtp/RtpSelector.h"
#include "Record/MP4Recorder.h"
using namespace std;
using namespace toolkit;

namespace toolkit {
    StatisticImp(mediakit::MultiMediaSourceMuxer);
}

namespace mediakit {

ProtocolOption::ProtocolOption() {
    GET_CONFIG(bool, s_to_hls, General::kPublishToHls);
    GET_CONFIG(bool, s_to_mp4, General::kPublishToMP4);
    GET_CONFIG(bool, s_enabel_audio, General::kEnableAudio);
    GET_CONFIG(bool, s_add_mute_audio, General::kAddMuteAudio);
    GET_CONFIG(uint32_t, s_continue_push_ms, General::kContinuePushMS);
	s_continue_push_ms = 0;// 这里无条件设置为 0 因为设置为1  再ffmpeg推流，异常时时会有问题

    enable_hls = s_to_hls;
    enable_mp4 = s_to_mp4;
    enable_audio = s_enabel_audio;
    add_mute_audio = s_add_mute_audio;
    continue_push_ms = s_continue_push_ms;
}

static std::shared_ptr<MediaSinkInterface> makeRecorder(MediaSource &sender, const vector<Track::Ptr> &tracks, Recorder::type type, const string &custom_path, size_t max_second){
    auto recorder = Recorder::createRecorder(type, sender.getVhost(), sender.getApp(), sender.getId(), custom_path, max_second);
    for (auto &track : tracks) {
        recorder->addTrack(track);
    }
    return recorder;
}

static string getTrackInfoStr(const TrackSource *track_src){
    _StrPrinter codec_info;
    auto tracks = track_src->getTracks(true);
    for (auto &track : tracks) {
        auto codec_type = track->getTrackType();
        codec_info << track->getCodecName();
        switch (codec_type) {
            case TrackAudio : {
                auto audio_track = dynamic_pointer_cast<AudioTrack>(track);
                codec_info << "["
                           << audio_track->getAudioSampleRate() << "/"
                           << audio_track->getAudioChannel() << "/"
                           << audio_track->getAudioSampleBit() << "] ";
                break;
            }
            case TrackVideo : {
                auto video_track = dynamic_pointer_cast<VideoTrack>(track);
                codec_info << "["
                           << video_track->getVideoWidth() << "/"
                           << video_track->getVideoHeight() << "/"
                           << round(video_track->getVideoFps()) << "] ";
                break;
            }
            default:
                break;
        }
    }
    return std::move(codec_info);
}

MultiMediaSourceMuxer::MultiMediaSourceMuxer(const string &vhost, const string &app, const string &stream, float dur_sec, const ProtocolOption &option) {
    _get_origin_url = [this, vhost, app, stream]() {
        auto ret = getOriginUrl(*MediaSource::NullMediaSource);
        if (!ret.empty()) {
            return ret;
        }
        return vhost + "/" + app + "/" + stream;
    };

    if (option.enable_rtmp) {
        _rtmp = std::make_shared<RtmpMediaSourceMuxer>(vhost, app, stream, std::make_shared<TitleMeta>(dur_sec));
    }
    if (option.enable_rtsp) {
        _rtsp = std::make_shared<RtspMediaSourceMuxer>(vhost, app, stream, std::make_shared<TitleSdp>(dur_sec));
    }
    if (option.enable_hls) {
        _hls = dynamic_pointer_cast<HlsRecorder>(Recorder::createRecorder(Recorder::type_hls, vhost, app, stream, option.hls_save_path));
    }
    if (option.enable_mp4) {
        _mp4 = Recorder::createRecorder(Recorder::type_mp4, vhost, app, stream, option.mp4_save_path, option.mp4_max_second);
    }
    if (option.enable_ts) {
        _ts = std::make_shared<TSMediaSourceMuxer>(vhost, app, stream);
    }
#if defined(ENABLE_MP4)
    if (option.enable_fmp4) {
        _fmp4 = std::make_shared<FMP4MediaSourceMuxer>(vhost, app, stream);
    }
#endif

    //音频相关设置
    enableAudio(option.enable_audio);
    enableMuteAudio(option.add_mute_audio);
	m_streamId = stream;

    _media_info._schema = app;
    _media_info._vhost = vhost;
    _media_info._app = app;
    _media_info._streamid = stream;
}

void MultiMediaSourceMuxer::setMediaListener(const std::weak_ptr<MediaSourceEvent> &listener) {
    setDelegate(listener);

    auto self = shared_from_this();
    //拦截事件
    if (_rtmp) {
        _rtmp->setListener(self);
    }
    if (_rtsp) {
        _rtsp->setListener(self);
    }
    if (_ts) {
        _ts->setListener(self);
    }
#if defined(ENABLE_MP4)
    if (_fmp4) {
        _fmp4->setListener(self);
    }
#endif
    auto hls = _hls;
    if (hls) {
        hls->setListener(self);
    }
}

void MultiMediaSourceMuxer::setTrackListener(const std::weak_ptr<Listener> &listener) {
    _track_listener = listener;
}

int MultiMediaSourceMuxer::totalReaderCount() const {
    auto hls = _hls;
    auto ret = (_rtsp ? _rtsp->readerCount() : 0) +
               (_rtmp ? _rtmp->readerCount() : 0) +
               (_ts ? _ts->readerCount() : 0) +
               #if defined(ENABLE_MP4)
               (_fmp4 ? _fmp4->readerCount() : 0) +
               #endif
               (hls ? hls->readerCount() : 0);

#if defined(ENABLE_RTPPROXY)
    return ret + (int)_rtp_sender.size();
#else
    return ret;
#endif
}

void MultiMediaSourceMuxer::setTimeStamp(uint32_t stamp) {
    if (_rtmp) {
        _rtmp->setTimeStamp(stamp);
    }
    if (_rtsp) {
        _rtsp->setTimeStamp(stamp);
    }
}

int MultiMediaSourceMuxer::totalReaderCount(MediaSource &sender) {
    auto listener = getDelegate();
    if (!listener) {
        return totalReaderCount();
    }
    return listener->totalReaderCount(sender);
}

//此函数可能跨线程调用
bool MultiMediaSourceMuxer::setupRecord(MediaSource &sender, Recorder::type type, bool start, const string &custom_path, size_t max_second) {
    switch (type) {
        case Recorder::type_hls : {
            if (start && !_hls) {
                //开始录制
                auto hls = dynamic_pointer_cast<HlsRecorder>(makeRecorder(sender, getTracks(), type, custom_path, max_second));
                if (hls) {
                    //设置HlsMediaSource的事件监听器
                    hls->setListener(shared_from_this());
                }
                _hls = hls;
                if (_hls)
                    _hls->SetAppLayerDataHelper(m_pAppLayerDataHelper);
            } else if (!start && _hls) {
                //停止录制
                _hls = nullptr;
            }
            return true;
        }
        case Recorder::type_mp4 : {
            if (start && !_mp4) {
                //开始录制
                _mp4 = makeRecorder(sender, getTracks(), type, custom_path, max_second);
                if (_mp4)
                    _mp4->SetAppLayerDataHelper(m_pAppLayerDataHelper);
				InfoL << "make mp4 recorder, start record, sender.getId(): " << sender.getId();
            } else if (!start && _mp4) {
                //停止录制
                _mp4 = nullptr;
				InfoL << "stop mp4 recorderd, sender.getId(): " << sender.getId();
            }
            return true;
        }
        default : return false;
    }
}

std::string MultiMediaSourceMuxer::getRecordMp4FilePath()
{
	if (_mp4)
	{
		std::shared_ptr<MP4Recorder> mp4 = std::dynamic_pointer_cast<MP4Recorder>(_mp4);
		if (mp4)
			return mp4->getRecordMp4FilePath();
	}
	return "";
}
uint64_t MultiMediaSourceMuxer::getMp4Duration()
{
	if (_mp4)
	{
		std::shared_ptr<MP4Recorder> mp4 = std::dynamic_pointer_cast<MP4Recorder>(_mp4);
		if (mp4)
			return mp4->getMp4Duration();
	}
	return 0;
}

//此函数可能跨线程调用
bool MultiMediaSourceMuxer::isRecording(MediaSource &sender, Recorder::type type) {
    switch (type){
        case Recorder::type_hls :
            return !!_hls;
        case Recorder::type_mp4 :
            return !!_mp4;
        default:
            return false;
    }
}

void MultiMediaSourceMuxer::startSendRtp(MediaSource &, const MediaSourceEvent::SendRtpArgs &args, const std::function<void(uint16_t, const toolkit::SockException &)> cb) {
#if defined(ENABLE_RTPPROXY)
	
	bool bSendBack = args.SendBackUseSameSock;
	RtpSender::Ptr rtp_sender = NULL;
	InfoL << "start send rtp" << bSendBack << " " << args.is_udp;
	if (bSendBack&&args.is_udp)//原路返回
	{
		std::string  sIpDest = args.dst_url;
		int nDestPort = args.dst_port;
		rtp_sender = std::make_shared<RtpSender>(mediakit::RtpSession::GetSocketPtrByDestIPPort(sIpDest, nDestPort, true));
		RtpProcess::Ptr pRtpProcess = NULL;
		//并且根据流ID判断是 音频类型
		pRtpProcess = mediakit::RtpSession::GetRtpProcessPtrPtrByDestIPPort(sIpDest, nDestPort, true);
		if (pRtpProcess)
		{
			InfoL << "start send rtp find succ the dest as rtp recv " << sIpDest.c_str() << "  " << nDestPort;
			//TODO pRtpProcess->SetProperty(PID_AUDIO_TALK_PEER_STREAM, (void*)m_streamId.c_str(), m_streamId.length());
		}
		else
			InfoL << "start send rtp find fail the dest as rtp recv " << sIpDest.c_str() << "  " << nDestPort;
	}
	else
		rtp_sender = std::make_shared<RtpSender>();
    weak_ptr<MultiMediaSourceMuxer> weak_self = shared_from_this();
	std::string  sStreamID = m_streamId;
    rtp_sender->startSend(args,
		[sStreamID,args, weak_self, rtp_sender, cb](uint16_t local_port, const SockException &ex) {
        cb(local_port, ex);
        auto strong_self = weak_self.lock();
        if (!strong_self || ex) {
            return;
        }
        for (auto &track : strong_self->getTracks(false)) {
            rtp_sender->addTrack(track);
        }
        rtp_sender->addTrackCompleted();
        strong_self->_rtp_sender[args.ssrc] = rtp_sender;
		
		rtp_sender->SetSendErrorCB([weak_self, sStreamID](uint16_t local_port, const MediaSourceEvent::SendRtpArgs &args, const SockException &ex, const std::string &sErrorInfo)
		{
			auto strong_self = weak_self.lock();
			if ( strong_self && ex)
			{
				// TODO
				//NoticeCenter::Instance().emitEvent(Broadcast::kBroadcast_RtpSendError, sStreamID, args, ex, sErrorInfo);

				return;
			}
		}
		);
    }
	 
	 
	);
#else
    cb(0, SockException(Err_other, "该功能未启用，编译时请打开ENABLE_RTPPROXY宏"));
#endif//ENABLE_RTPPROXY
}

bool MultiMediaSourceMuxer::stopSendRtp(MediaSource &sender, const string &ssrc) {
#if defined(ENABLE_RTPPROXY)
    std::unique_ptr<onceToken> token;
    if (&sender != MediaSource::NullMediaSource) {
        token.reset(new onceToken(nullptr, [&]() {
            //关闭rtp推流，可能触发无人观看事件
            MediaSourceEventInterceptor::onReaderChanged(sender, totalReaderCount());
        }));
    }
    if (ssrc.empty()) {
        //关闭全部
        auto size = _rtp_sender.size();
        _rtp_sender.clear();
        return size;
    }
    //关闭特定的
    return _rtp_sender.erase(ssrc);
#else
    return false;
#endif//ENABLE_RTPPROXY
}

vector<Track::Ptr> MultiMediaSourceMuxer::getMediaTracks(MediaSource &sender, bool trackReady) const {
    return getTracks(trackReady);
}

bool MultiMediaSourceMuxer::onTrackReady(const Track::Ptr &track) {
    if (CodecL16 == track->getCodecId()) {
        WarnL << "L16音频格式目前只支持RTSP协议推流拉流!!!";
        return false;
    }

    bool ret = false;
    if (_rtmp) {
        ret = _rtmp->addTrack(track) ? true : ret;
    }
    if (_rtsp) {
        ret = _rtsp->addTrack(track) ? true : ret;
    }
    if (_ts) {
        ret = _ts->addTrack(track) ? true : ret;
    }
#if defined(ENABLE_MP4)
    if (_fmp4) {
        ret = _fmp4->addTrack(track) ? true : ret;
    }
#endif

    //拷贝智能指针，目的是为了防止跨线程调用设置录像相关api导致的线程竞争问题
    auto hls = _hls;
    if (hls) {
        ret = hls->addTrack(track) ? true : ret;
    }
    auto mp4 = _mp4;
    if (mp4) {
        ret = mp4->addTrack(track) ? true : ret;
    }
    return ret;
}

void MultiMediaSourceMuxer::onAllTrackReady() {
    setMediaListener(getDelegate());

    if (_rtmp) {
        _rtmp->onAllTrackReady();
    }
    if (_rtsp) {
        _rtsp->onAllTrackReady();
    }
#if defined(ENABLE_MP4)
    if (_fmp4) {
        _fmp4->onAllTrackReady();
    }
#endif
    auto listener = _track_listener.lock();
    if (listener) {
        listener->onAllTrackReady();
    }
    InfoL << "stream: " << _get_origin_url() << " , codec info: " << getTrackInfoStr(this);
}

void MultiMediaSourceMuxer::resetTracks() {
    MediaSink::resetTracks();

    if (_rtmp) {
        _rtmp->resetTracks();
    }
    if (_rtsp) {
        _rtsp->resetTracks();
    }
    if (_ts) {
        _ts->resetTracks();
    }
#if defined(ENABLE_MP4)
    if (_fmp4) {
        _fmp4->resetTracks();
    }
#endif

#if defined(ENABLE_RTPPROXY)
    for (auto &pr : _rtp_sender) {
        pr.second->resetTracks();
    }
#endif

    //拷贝智能指针，目的是为了防止跨线程调用设置录像相关api导致的线程竞争问题
    auto hls = _hls;
    if (hls) {
        hls->resetTracks();
    }

    auto mp4 = _mp4;
    if (mp4) {
        mp4->resetTracks();
    }
}

bool MultiMediaSourceMuxer::onTrackFrame(const Frame::Ptr &frame_in) {
    GET_CONFIG(bool, modify_stamp, General::kModifyStamp);
    auto frame = frame_in;
    if (modify_stamp) {
        //开启了时间戳覆盖
        frame = std::make_shared<FrameStamp>(frame, _stamp[frame->getTrackType()],true);
    }

    bool ret = false;
    if (_rtmp) {
        ret = _rtmp->inputFrame(frame) ? true : ret;
    }
    if (_rtsp) {
        ret = _rtsp->inputFrame(frame) ? true : ret;
    }
    if (_ts) {
        ret = _ts->inputFrame(frame) ? true : ret;
    }

    //拷贝智能指针，目的是为了防止跨线程调用设置录像相关api导致的线程竞争问题
    //此处使用智能指针拷贝来确保线程安全，比互斥锁性能更优
    auto hls = _hls;
    if (hls) {
        ret = hls->inputFrame(frame) ? true : ret;
    }
    auto mp4 = _mp4;
    if (mp4) {
        ret = mp4->inputFrame(frame) ? true : ret;
    }

#if defined(ENABLE_MP4)
    if (_fmp4) {
        ret = _fmp4->inputFrame(frame) ? true : ret;
    }
#endif

#if defined(ENABLE_RTPPROXY)
    for (auto &pr : _rtp_sender) {
        ret = pr.second->inputFrame(frame) ? true : ret;
    }
#endif //ENABLE_RTPPROXY
    return ret;
}

bool MultiMediaSourceMuxer::isEnabled(){
    GET_CONFIG(uint32_t, stream_none_reader_delay_ms, General::kStreamNoneReaderDelayMS);
    if (!_is_enable || _last_check.elapsedTime() > stream_none_reader_delay_ms) {
        //无人观看时，每次检查是否真的无人观看
        //有人观看时，则延迟一定时间检查一遍是否无人观看了(节省性能)
        auto hls = _hls;
        auto flag = (_rtmp ? _rtmp->isEnabled() : false) ||
                    (_rtsp ? _rtsp->isEnabled() : false) ||
                    (_ts ? _ts->isEnabled() : false) ||
                    #if defined(ENABLE_MP4)
                    (_fmp4 ? _fmp4->isEnabled() : false) ||
                    #endif
                    (hls ? hls->isEnabled() : false) || _mp4;

#if defined(ENABLE_RTPPROXY)
        _is_enable = flag || _rtp_sender.size();
#else
        _is_enable = flag;
#endif //ENABLE_RTPPROXY
        if (_is_enable) {
            //无人观看时，不刷新计时器,因为无人观看时每次都会检查一遍，所以刷新计数器无意义且浪费cpu
            _last_check.resetTime();
        }
    }
    return _is_enable;
}
//static constexpr char kRtpAppName[] = "rtp";
//void MultiMediaSourceMuxer::onRegist(MediaSource& sender, bool regist)
//{
//    if (regist)
//    {
//       
//        if (sender.getSchema() == RTMP_SCHEMA  &&sender.getApp()==_media_info._app && regist)
//        {
//            
//            if (m_pAppLayerDataHelper && m_pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4))
//            {
//                GET_CONFIG(string, video_transfer_url, VideoTransferCfg::kVideoTransferUrl);//文件上传后hook地址
//                GET_CONFIG(int, video_transfer_has_gpu, VideoTransferCfg::kVideoTransferHasGPU);//文件上传后hook地址
//                if (video_transfer_url.length() && video_transfer_has_gpu)
//                {
//
//                }
//                else
//                {
//                   
//                    sender.setupRecord(Recorder::type_mp4, true, "", 0);
//                    
//                }
//            }
//
//            InfoL << "MultiMediaSourceMuxer recv OnRegiest msg streamid" << sender.getId();
//        }
//    }
//}
void MultiMediaSourceMuxer::StartMp4RecordTimeOutCheck()
{
    if (m_pAppLayerDataHelper && !m_pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4))
    {
        InfoL << _media_info._streamid << " 不用于 录制";
        return;
    }

    int time_out_sec = toolkit::mINI::Instance()[General::kMp4RecordTimeoutSec];

    std::weak_ptr<MultiMediaSourceMuxer> weak_self = shared_from_this();
    _mp4_record_timer = std::make_shared<Timer>(20.0F, [weak_self, time_out_sec]() {
        auto strong_self = weak_self.lock();
        if (strong_self)
        {
            MediaInfo info = strong_self->_media_info;
            Recorder::type type = Recorder::type_mp4;
            auto src = MediaSource::find(RTMP_SCHEMA, info._vhost, info._app, info._streamid);
            InfoL << "mp4 record timer event, time_out_sec:" << time_out_sec << ", mp4 duration " << strong_self->getMp4Duration();
            if (src && src->isRecording(type))
            {
                if (strong_self->getMp4Duration() > time_out_sec)
                {
                    InfoL << "mp4 record max time:" << time_out_sec << "s, mp4 duration:" << strong_self->getMp4Duration() << "s, this functin will stop mp4 record and emit noreader event";
                    auto result = src->setupRecord(type, false, "", 0);
                    strong_self->SetIsForRecord(false);
                    return false;
                }
            }
        }
        return true;
        }, nullptr);
}
}//namespace mediakit