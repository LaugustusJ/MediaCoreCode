/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_RTPPROCESS_H
#define CMICT_MEDIAKIT_RTPPROCESS_H

#if defined(ENABLE_RTPPROXY)
#include "ProcessInterface.h"
#include "Common/MultiMediaSourceMuxer.h"
#include "AppLayerDataDef/UnAuthorRtpDataDealer.h"
 namespace mediakit {
class RtpProcess : public toolkit::SockInfo, public MediaSinkInterface, public MediaSourceEventInterceptor,public std::enable_shared_from_this<RtpProcess>{

public:
	
public:
    typedef std::shared_ptr<RtpProcess> Ptr;
    friend class RtpProcessHelper;
    RtpProcess(const std::string& stream_id);
    ~RtpProcess();

    /**
     * 输入rtp
     * @param is_udp 是否为udp模式
     * @param sock 本地监听的socket
     * @param data rtp数据指针
     * @param len rtp数据长度
     * @param addr 数据源地址
     * @param dts_out 解析出最新的dts
     * @return 是否解析成功
     */
    bool inputRtp(bool is_udp, const toolkit::Socket::Ptr &sock, const char *data, size_t len, const struct sockaddr *addr , uint32_t *dts_out = nullptr);

    /**
     * 是否超时，用于超时移除对象
     */
    bool alive();

    /**
     * 超时时被RtpSelector移除时触发
     */
    void onDetach();

    /**
     * 设置onDetach事件回调
     */
    void setOnDetach(const std::function<void()> &cb);

    /**
     * 设置onDetach事件回调,false检查RTP超时，true停止
     */
    void setStopCheckRtp(bool is_check=false);

	/**
     * 定期检测mp4录制时长信息
     */
	void StartMp4RecordTimeOutCheck();

	/**
     * 获取Mp4已经录制时长
     */
	uint64_t getMp4Duration()
	{
		if (_muxer)
			return _muxer->getMp4Duration();
		return 0;
	}

	std::string getRecordMp4FilePath()
	{
		if (_muxer)
			return _muxer->getRecordMp4FilePath();
		return "";
	}

    /// SockInfo override
    std::string get_local_ip() override;
    uint16_t get_local_port() override;
    std::string get_peer_ip() override;
    uint16_t get_peer_port() override;
    std::string getIdentifier() const override;

    int getTotalReaderCount();
    void setListener(const std::weak_ptr<MediaSourceEvent> &listener);
	bool IsSame(RtpProcess&orther);
	void SetUnAuthorRtpData(bool bUnAuthor)
	{
		m_bIsUnAuthorRtpData = bUnAuthor;
	}
	 bool IsUnAuthorRtpData( )
	{
		return m_bIsUnAuthorRtpData  ;
	}
     void onRegist(MediaSource& sender, bool regist) override;
protected:
    bool inputFrame(const Frame::Ptr &frame) override;
    bool addTrack(const Track::Ptr & track) override;
    void addTrackCompleted() override;
    void resetTracks() override {};

    //// MediaSourceEvent override ////
    MediaOriginType getOriginType(MediaSource &sender) const override;
    std::string getOriginUrl(MediaSource &sender) const override;
    std::shared_ptr<SockInfo> getOriginSock(MediaSource &sender) const override;
    toolkit::EventPoller::Ptr getOwnerPoller(MediaSource &sender) override;

private:
    void emitOnPublish();
    void doCachedFunc();
public:
    void SetNetWorkIsTcpOrUDP(bool bIsTcp)
    {
        m_bNetWorkIsTcp = bIsTcp;
    }
    ProcessInterface::Ptr GetProcess() { return _process; }
    
private:
    uint32_t _dts = 0;
    uint64_t _total_bytes = 0;
    std::unique_ptr<sockaddr_storage> _addr;
    toolkit::Socket::Ptr _sock;
    //MediaInfo _media_info;
    toolkit::Ticker _last_frame_time;
    std::function<void()> _on_detach;
    std::shared_ptr<FILE> _save_file_rtp;
    std::shared_ptr<FILE> _save_file_video;
    ProcessInterface::Ptr _process;
    MultiMediaSourceMuxer::Ptr _muxer;
    std::atomic_bool _stop_rtp_check{false};
    std::atomic_flag _busy_flag{false};
    toolkit::Ticker _last_check_alive;
    std::recursive_mutex _func_mtx;
    std::deque<std::function<void()> > _cached_func;
	sockaddr m_sockRemoteAddr;
	bool bFirstInput = true;
	bool m_bIsUnAuthorRtpData = false;
    bool StreamCreateOverTime(int nOverTime);
 public:
    
    void SetIsForRecord(bool bForRecord)
    {
        
        if (!bForRecord)
        {
            _mp4_record_timer = nullptr;
        }
    }
public:
	mutable recursive_mutex m_ReuseMutex;;
    long long m_llLastReuseableTime = 0;
    bool  m_bHasSendNoreaderEvent = false;
public:
	void   SetRecvRtpTimeOut(bool bTimeOut);
	bool   IsRecvRtpTimeOut();
private:
	bool   m_bIsRecvTimeOut;
public:
	int m_bHasCreateRtmpSource = 0;
	long long   m_nNoReaderDelayTime = 18000;
	toolkit::ObjectStatistic<RtpProcess> _statistic;
	Timer::Ptr _decode_ps_timer = NULL;							//解析PS超时时间
	Timer::Ptr _mp4_record_timer = NULL;						//录制视频最大时间限制
	 								//是否为视频录制流，视频录制流时不触发noreader
	Recorder::type _eRecord_video_type = Recorder::type_mp4;	//默认存储MP4
	MediaInfo _media_info;
    bool m_bNetWorkIsTcp = false;
public:
    void SetAppLayerDataHelper(std::shared_ptr< IAppLayerDataHelper>pHelper) {
        m_pAppLayerDataHelper = pHelper;
        if (pHelper)
            m_nNoReaderDelayTime = pHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_NONE_READER_DELAY_TIME);
    }
    std::shared_ptr< IAppLayerDataHelper> GetAppLayerDataHelper()
    {
        return m_pAppLayerDataHelper;
    }
    uint64_t GetRecRtpTime() { return m_llRecRtpTimeMs; }
protected:
    std::shared_ptr< IAppLayerDataHelper>m_pAppLayerDataHelper = nullptr;
    uint64_t m_llRecRtpTimeMs = 0;           // 从发送INVITE到收流时长，单位毫秒
};

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_RTPPROCESS_H
