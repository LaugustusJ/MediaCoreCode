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
#include "RtpProcess.h"
#include "Http/HttpTSPlayer.h"
#include "RtpSelector.h"
using namespace std;
using namespace toolkit;

static constexpr char kRtpAppName[] = "rtp";
//在创建_muxer对象前(也就是推流鉴权成功前)，需要先缓存frame，这样可以防止丢包，提高体验
//但是同时需要控制缓冲长度，防止内存溢出。200帧数据，大概有10秒数据，应该足矣等待鉴权hook返回
static constexpr size_t kMaxCachedFrame = 200;
namespace toolkit {
	StatisticImp(mediakit::RtpProcess);
}


namespace mediakit {

RtpProcess::RtpProcess(const string &stream_id) {
    _media_info._schema = kRtpAppName;
    _media_info._vhost = DEFAULT_VHOST;
    _media_info._app = kRtpAppName;
    _media_info._streamid = stream_id;

    GET_CONFIG(string, dump_dir, RtpProxy::kDumpDir);
    {
        FILE *fp = !dump_dir.empty() ? File::create_file(File::absolutePath(_media_info._streamid + ".rtp", dump_dir).data(), "wb") : nullptr;
        if (fp) {
            _save_file_rtp.reset(fp, [](FILE *fp) {
                fclose(fp);
            });
        }
    }

    {
        FILE *fp = !dump_dir.empty() ? File::create_file(File::absolutePath(_media_info._streamid + ".video", dump_dir).data(), "wb") : nullptr;
        if (fp) {
            _save_file_video.reset(fp, [](FILE *fp) {
                fclose(fp);
            });
        }
    }

}

RtpProcess::~RtpProcess() {
    uint64_t duration = (_last_frame_time.createdTime() - _last_frame_time.elapsedTime()) / 1000;
    WarnP(this) << "RTP推流器("
                << _media_info._vhost << "/"
                << _media_info._app << "/"
                << _media_info._streamid << "/"
                << ")断开,耗时(s):" << duration;

    //流量统计事件广播
    GET_CONFIG(uint32_t, iFlowThreshold, General::kFlowThreshold);
    if (_total_bytes >= iFlowThreshold * 1024) {
        NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastFlowReport, _media_info, _total_bytes, duration, false, static_cast<SockInfo &>(*this));
    }
    _mp4_record_timer = nullptr;
}
static bool bIsRtpPacket(char *pData ,int len)
{
	if (len < RtpPacket::kRtpHeaderSize) {
		WarnL << "rtp包太小:" << len;
		return false;
	}
	if (len > 10240)
	{
		WarnL << "超大的rtp包:" << len << " > " << 10240;
		return false;
	}
	 
	RtpHeader *header = (RtpHeader *)pData;
	if (header->version != RtpPacket::kRtpVersion) {
		return false;
	}
	if (!header->getPayloadSize(len))
	{
		//无有效负载的rtp包
		return false;
	}
	return true;
}
bool RtpProcess::inputRtp(bool is_udp, const Socket::Ptr &sock, const char *data, size_t len, const struct sockaddr *addr, uint32_t *dts_out) {
    auto is_busy = _busy_flag.test_and_set();
    if (is_busy) {
        //其他线程正在执行本函数
        WarnP(this) << "其他线程正在执行本函数";
        return false;
    }
    //没有其他线程执行本函数
    onceToken token(nullptr, [&]() {
        //本函数执行完毕时，释放状态
        _busy_flag.clear();
    });

    if (!_sock) {
        //第一次运行本函数
        _sock = sock;
        _addr.reset(new sockaddr_storage(*((sockaddr_storage *)addr)));
        emitOnPublish();
    }

    _total_bytes += len;
    if (_save_file_rtp) {
        uint16_t size = (uint16_t)len;
        size = htons(size);
        fwrite((uint8_t *) &size, 2, 1, _save_file_rtp.get());
        fwrite((uint8_t *) data, len, 1, _save_file_rtp.get());
    }
    if (!_process) {
        _process = std::make_shared<GB28181Process>(_media_info, this);
        m_llRecRtpTimeMs = getCurrentMillisecond();
    }

    GET_CONFIG(string, dump_dir, RtpProxy::kDumpDir);
    if (_muxer && !_muxer->isEnabled() && !dts_out && dump_dir.empty()) {
        //无人访问、且不取时间戳、不导出调试文件时，我们可以直接丢弃数据
        _last_frame_time.resetTime();
        return false;
    }

    bool ret = _process ? _process->inputRtp(is_udp, data, len) : false;
    if (dts_out) {
        *dts_out = _dts;
    }
    return ret;
}

bool RtpProcess::inputFrame(const Frame::Ptr &frame) {
	if (IsUnAuthorRtpData())
	{
		_last_frame_time.resetTime();
		return false;
	}
    _dts = frame->dts();
    if (_save_file_video && frame->getTrackType() == TrackVideo) {
        fwrite((uint8_t *) frame->data(), frame->size(), 1, _save_file_video.get());
    }
    if (_muxer) {
        _last_frame_time.resetTime();
        return _muxer->inputFrame(frame);
    }
    if (_cached_func.size() > kMaxCachedFrame) {
        WarnL << "cached frame of track(" << frame->getCodecName() << ") is too much, now dropped, please check your on_publish hook url in config.ini file";
        return false;
    }
    auto frame_cached = Frame::getCacheAbleFrame(frame);
    lock_guard<recursive_mutex> lck(_func_mtx);
    _cached_func.emplace_back([this, frame_cached]() {
        _last_frame_time.resetTime();
        _muxer->inputFrame(frame_cached);
    });
    return true;
}

bool RtpProcess::addTrack(const Track::Ptr &track) {
    if (_muxer) {
        return _muxer->addTrack(track);
    }

    lock_guard<recursive_mutex> lck(_func_mtx);
    _cached_func.emplace_back([this, track]() {
        _muxer->addTrack(track);
    });
    return true;
}

void RtpProcess::addTrackCompleted() {
    if (_muxer) {
        _muxer->addTrackCompleted();
		_decode_ps_timer = nullptr;
    } else {
        lock_guard<recursive_mutex> lck(_func_mtx);
        _cached_func.emplace_back([this]() {
            _muxer->addTrackCompleted();
			_decode_ps_timer = nullptr;
        });
    }
}

void RtpProcess::doCachedFunc() {
    lock_guard<recursive_mutex> lck(_func_mtx);
    for (auto &func : _cached_func) {
        func();
    }
    _cached_func.clear();
}

bool RtpProcess::alive() {
    if (_stop_rtp_check.load()) {
        if(_last_check_alive.elapsedTime() > 5 * 60 * 1000){
            //最多暂停5分钟的rtp超时检测，因为NAT映射有效期一般不会太长
            _stop_rtp_check = false;
        } else {
            return true;
        }
    }
    if (IsUnAuthorRtpData()&& m_bNetWorkIsTcp)
    {
        InfoL << "streamid "<< _media_info._streamid <<" is tcp and UnAuthorRtpData so deal as recv timeout";
        return false;
    }
    GET_CONFIG(int , nOverTime, General::kMaxWaitCreateRtmpStreamFromRtpRecv);

    if (StreamCreateOverTime(nOverTime))
    {
        InfoL << "streamid " << _media_info._streamid << " StreamCreateOverTime  产生观看流超时 处理异常";
        bool bIsDynamicPortServer = false;
        auto flag = NoticeCenter::Instance().emitEvent(Broadcast::kBroadcast_CreateStreamFailInLimitTime, _media_info._streamid, nOverTime, bIsDynamicPortServer);
        return false;
    }
    
    _last_check_alive.resetTime();
   
    GET_CONFIG(uint64_t, timeoutSec, RtpProxy::kTimeoutSec)
    if (_last_frame_time.elapsedTime() / 1000 < timeoutSec) {
        return true;
    }
    return false;
}
bool RtpProcess::StreamCreateOverTime(int nOverTime)
{
    if (!m_bHasCreateRtmpSource&& m_pAppLayerDataHelper)
    {
        long long llTimeNow = time(nullptr);
        long long llTimeSipInvite = m_pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_TIME);
        if (llTimeNow - llTimeSipInvite >= nOverTime)
        {
            std::string sDevID = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
            std::string sChannelID = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
            std::string sCAllID = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
            InfoL << "create valide Stream Fial , streamid :" << _media_info._streamid << ", device_id:" << sDevID << ", channel_id" << sChannelID <<", call_id" << sCAllID;
            return true;
        }
    }
    
    return false;
}

void RtpProcess::setStopCheckRtp(bool is_check){
    _stop_rtp_check = is_check;
    if (!is_check) {
        _last_frame_time.resetTime();
    }
}

void RtpProcess::onDetach() {
    if (_on_detach) {
        _on_detach();
    }
}

void RtpProcess::setOnDetach(const function<void()> &cb) {
    _on_detach = cb;
}

string RtpProcess::get_peer_ip() {
    if (!_addr) {
        return "::";
    }
    return SockUtil::inet_ntoa((sockaddr *)_addr.get());
}

uint16_t RtpProcess::get_peer_port() {
    if (!_addr) {
        return 0;
    }
    return SockUtil::inet_port((sockaddr *)_addr.get());
}

string RtpProcess::get_local_ip() {
    if (_sock) {
        return _sock->get_local_ip();
    }
    return "::";
}

uint16_t RtpProcess::get_local_port() {
    if (_sock) {
        return _sock->get_local_port();
    }
    return 0;
}

string RtpProcess::getIdentifier() const {
    return _media_info._streamid;
}

int RtpProcess::getTotalReaderCount() {
    return _muxer ? _muxer->totalReaderCount() : 0;
}

void RtpProcess::setListener(const std::weak_ptr<MediaSourceEvent> &listener) {
    setDelegate(listener);
}

void RtpProcess::emitOnPublish() {
    weak_ptr<RtpProcess> weak_self = shared_from_this();
    Broadcast::PublishAuthInvoker invoker = [weak_self](const string &err, const ProtocolOption &option) {
        auto strong_self = weak_self.lock();
        if (!strong_self) {
            return;
        }
		int nUnTestUnAuthorData = 1;

        if (err.empty()) {
            strong_self->_muxer = std::make_shared<MultiMediaSourceMuxer>(strong_self->_media_info._vhost,
                                                                          strong_self->_media_info._app,
                                                                          strong_self->_media_info._streamid, 0.0f,
                                                                          option);
			int nValue =0;
			 if(strong_self->GetAppLayerDataHelper())
                InfoL<<"Rtp Process 设置用户层数据 "<< strong_self->_media_info._streamid <<" 不为空" ;
             else
                 InfoL << "Rtp Process 设置用户层数据 " << strong_self->_media_info._streamid << " 为空";

			strong_self->_muxer->SetAppLayerDataHelper(strong_self->GetAppLayerDataHelper());
			
			 
            strong_self->_muxer->setMediaListener(strong_self);
            strong_self->doCachedFunc();
            InfoP(strong_self) << "允许RTP推流";
        } else {
            WarnP(strong_self) << "禁止RTP推流:" << err;
			std::string streamID = strong_self->getIdentifier();
			WarnL << "find invalid stream, " <<"streamID: " << streamID;
			WarnP(strong_self) << "设定为脏数据" << err;

			strong_self->SetUnAuthorRtpData(true);
        }
    };

    //触发推流鉴权事件
    auto flag = NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastMediaPublish, MediaOriginType::rtp_push, _media_info, invoker, static_cast<SockInfo &>(*this));
    if (!flag) {
        //该事件无人监听,默认不鉴权
        invoker("", ProtocolOption());
    }

	GET_CONFIG(int, maxWaitMS, mediakit::General::kAnalyzePSMaxTime);
	int tempMaxWaitMS = maxWaitMS;
	_decode_ps_timer = std::make_shared<Timer>(maxWaitMS / 1000.0F, [weak_self, tempMaxWaitMS]() {
		auto strong_self = weak_self.lock();
		if (!strong_self || !strong_self->_muxer) {
			return false;
		}
		strong_self->_decode_ps_timer = nullptr;
		std::stringstream strstream;
		//if (strong_self->_muxer->IsVideoTrackReady())
		//	strstream << "video track is found, but decode ps timeout! analyze_ps_max_time: " << tempMaxWaitMS << "ms.";
		//else
		//	strstream << "find video track timeout! analyze_ps_max_time: " << tempMaxWaitMS << "ms.";
		strstream << "analyze ps timeout, analyze_ps_max_time: " << tempMaxWaitMS << "ms.";
		std::string msg = strstream.str();
		NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastPSDecoderFail, strong_self->getIdentifier(), msg);
		return false;
	}, nullptr);
}

MediaOriginType RtpProcess::getOriginType(MediaSource &sender) const{
    return MediaOriginType::rtp_push;
}

string RtpProcess::getOriginUrl(MediaSource &sender) const {
    return _media_info._schema + "://" + _media_info._vhost + "/" + _media_info._app + "/" + _media_info._streamid;
}

std::shared_ptr<SockInfo> RtpProcess::getOriginSock(MediaSource &sender) const {
    return const_cast<RtpProcess *>(this)->shared_from_this();
}

toolkit::EventPoller::Ptr RtpProcess::getOwnerPoller(MediaSource &sender) {
    return _sock ? _sock->getPoller() : nullptr;
}
bool RtpProcess::IsSame(RtpProcess&orther)
{
	if (this->get_peer_ip() == orther.get_peer_ip()
		&& this->get_peer_port() == orther.get_peer_port()
		&& this->get_local_ip() == orther.get_local_ip()
		&& this->get_local_port() == orther.get_local_port())
		return true;
	return false;
}
void  RtpProcess::SetRecvRtpTimeOut(bool bTimeOut)
{
	 
}
bool RtpProcess::IsRecvRtpTimeOut( )
{
	return m_bIsRecvTimeOut;
}
 

void RtpProcess::StartMp4RecordTimeOutCheck()
{
    if (m_pAppLayerDataHelper && !m_pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4))
    {
        InfoL << _media_info._streamid << " 不用于 录制";
        return;
    }
   
	int time_out_sec = toolkit::mINI::Instance()[General::kMp4RecordTimeoutSec];

	std::weak_ptr<RtpProcess> weak_self = shared_from_this();
	_mp4_record_timer = std::make_shared<Timer>(20.0F, [weak_self, time_out_sec]() {
		auto strong_self = weak_self.lock();
		if (strong_self)
		{
			MediaInfo info = strong_self->_media_info;
			Recorder::type type = strong_self->_eRecord_video_type;
			auto src = MediaSource::find(RTMP_SCHEMA, info._vhost, info._app, info._streamid);
			InfoL << "mp4 record timer event, time_out_sec:" << time_out_sec << ", mp4 duration " << strong_self->getMp4Duration();
			if (src && src->isRecording(type))
			{
				if (strong_self->getMp4Duration() > time_out_sec)
				{
					InfoL << "mp4 record max time:" << time_out_sec << "s, mp4 duration:" << strong_self->getMp4Duration() << "s, this functin will stop mp4 record and emit noreader event";
					auto result = src->setupRecord(type, false, "", 0);
					strong_self->SetIsForRecord(false) ;
					return false;
				}
			}
		}
		return true;
	}, nullptr);
}
void RtpProcess::onRegist(MediaSource& sender, bool regist)
{
    if (regist)
    {
        if (sender.getSchema() == RTMP_SCHEMA && sender.getApp() == "rtp"&& regist)
        {
            m_bHasCreateRtmpSource = true;
            if (m_pAppLayerDataHelper && m_pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4))
            {
                GET_CONFIG(string, video_transfer_url, VideoTransferCfg::kVideoTransferUrl);//文件上传后hook地址
                GET_CONFIG(int , video_transfer_has_gpu, VideoTransferCfg::kVideoTransferHasGPU);//文件上传后hook地址
                if (video_transfer_url.length()&& video_transfer_has_gpu)
                {

                }
                else
                {
                    InfoL << _media_info._streamid << " 用于 录制";
                    sender.setupRecord(_eRecord_video_type, true, "", 0);
                    StartMp4RecordTimeOutCheck();
                }
            }
            
            InfoL << " rtp process recv OnRegiest msg streamid" << sender.getId();
        }
    }
}
}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)