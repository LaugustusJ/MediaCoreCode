/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078Media_PROCESS_H
#define CMICT_MEDIAKIT_1078Media_PROCESS_H

#if defined(ENABLE_1078)
#include "1078ProcessInterface.h"
#include "Common/MultiMediaSourceMuxer.h"
 
#include"1078ProtocolDef.h"

 namespace mediakit {
class C1078MediaProcess : public toolkit::SockInfo, public MediaSinkInterface, public MediaSourceEventInterceptor,public std::enable_shared_from_this<C1078MediaProcess>{

public:
	
public:
    typedef std::shared_ptr<C1078MediaProcess> Ptr;
   
    C1078MediaProcess(const std::string& stream_id);
    ~C1078MediaProcess();

    /**
     * 输入1078媒体数据
     * @param is_udp 是否为udp模式
     * @param sock 本地监听的socket
     * @param data 1078数据指针
     * @param len 1078数据长度
     * @param addr 数据源地址
     * @param dts_out 解析出最新的dts
     * @return 是否解析成功
     */
    bool inputJtt1078MediaData(bool is_udp, const toolkit::Socket::Ptr &sock, const char *data, size_t len, const struct sockaddr *addr , uint32_t *dts_out = nullptr);

    /**
     * 是否超时，用于超时移除对象
     */
    bool alive();

    /**
     * 超时时被1078Selector移除时触发
     */
    void onDetach();

    /**
     * 设置onDetach事件回调
     */
    void setOnDetach(const std::function<void()> &cb);

    /**
     * 设置onDetach事件回调,false检查1078超时，true停止
     */
    void setStopCheck1078(bool is_check=false);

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
	bool IsSame(C1078MediaProcess&orther);
	void SetUnAuthor1078Data(bool bUnAuthor)
	{
		m_bIsUnAuthor1078Data = bUnAuthor;
	}
	 bool IsUnAuthor1078Data( )
	{
		return m_bIsUnAuthor1078Data  ;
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
    C1078ProcessInterface::Ptr GetProcess() { return _process; }
    
private:
    uint32_t _dts = 0;
    uint64_t _total_bytes = 0;
    std::unique_ptr<sockaddr_storage> _addr;
    toolkit::Socket::Ptr _sock;
    //MediaInfo _media_info;
    toolkit::Ticker _last_frame_time;
    std::function<void()> _on_detach;
    std::shared_ptr<FILE> _save_file_jtt1078;
    std::shared_ptr<FILE> _save_file_video;
    C1078ProcessInterface::Ptr _process;
    MultiMediaSourceMuxer::Ptr _muxer;
    std::atomic_bool _stop_1078_check{false};
    std::atomic_flag _busy_flag{false};
    toolkit::Ticker _last_check_alive;
    std::recursive_mutex _func_mtx;
    std::deque<std::function<void()> > _cached_func;
	sockaddr m_sockRemoteAddr;
	bool bFirstInput = true;
	bool m_bIsUnAuthor1078Data = false;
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
	void   SetRecv1078TimeOut(bool bTimeOut);
	bool   IsRecv1078TimeOut();
private:
	bool   m_bIsRecvTimeOut;
public:
	int m_bHasCreateRtmpSource = 0;
	long long   m_nNoReaderDelayTime = 18000;
	toolkit::ObjectStatistic<C1078MediaProcess> _statistic;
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
    uint64_t GetRec1078Time() { return m_llRec1078TimeMs; }
    void Set1078MediaVersion(E_JTT_1078_VERSION ver) { m_eJtt1078MediaVersion = ver; }
    E_JTT_1078_VERSION Get1078MediaVersion( ) { return m_eJtt1078MediaVersion  ; }

protected:
    std::shared_ptr< IAppLayerDataHelper>m_pAppLayerDataHelper = nullptr;
    uint64_t m_llRec1078TimeMs = 0;           // 从发送INVITE到收流时长，单位毫秒
    E_JTT_1078_VERSION  m_eJtt1078MediaVersion = E_JTT_1078_VERSION_UNKOWN;

};

}//namespace mediakit
#endif//defined(ENABLE_1078PROXY)
#endif //CMICT_MEDIAKIT_1078PROCESS_H
