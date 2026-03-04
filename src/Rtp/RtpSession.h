/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_RTPSESSION_H
#define CMICT_MEDIAKIT_RTPSESSION_H

#if defined(ENABLE_RTPPROXY)

#include "Network/TcpSession.h"
#include "RtpSplitter.h"
#include "RtpProcess.h"
#include "Util/TimeTicker.h"
namespace mediakit{

class RtpSession : public toolkit::Session, public RtpSplitter, public MediaSourceEvent {
	using Ptr = std::shared_ptr<RtpSession>;
public:
    static const std::string kStreamID;
    static const std::string kIsUDP;
    static const std::string kSSRC;

    RtpSession(const toolkit::Socket::Ptr &sock);
    ~RtpSession() override;
    void onRecv(const toolkit::Buffer::Ptr &) override;
    void onError(const toolkit::SockException &err) override;
    void onManager() override;
    void attachServer(const toolkit::Server &server) override;

protected:
    // 通知其停止推流
    bool close(MediaSource &sender,bool force) override;
    // 观看总人数
    int totalReaderCount(MediaSource &sender) override;
    // 收到rtp回调
    void onRtpPacket(const char *data, size_t len) override;

    const char *onSearchPacketTail(const char *data, size_t len) override;
		void OnRtpCheckError();
public:
	bool SetProperty(int nPID, void *pData, int nSize);
	bool GetProperty(int nPID, void *pData, int nSize);
	RtpProcess::Ptr GetRtpProcess();
private:
    bool _is_udp = false;
    bool _is_dynamic_server = false;

    bool _search_rtp = false;
    bool _search_rtp_finished = false;
    uint32_t _ssrc = 0;
    toolkit::Ticker _ticker;
    std::string _stream_id;
    struct sockaddr_storage _addr;
    RtpProcess::Ptr _process;
    std::shared_ptr<toolkit::ObjectStatistic<toolkit::TcpSession> > _statistic_tcp;
    std::shared_ptr<toolkit::ObjectStatistic<toolkit::UdpSession> > _statistic_udp;
public:
    void onTimerCheckRecvTimeOut();
	bool isUdp() { return _is_udp; }
    bool isDynamicServer() { return _is_dynamic_server; }
    long long m_llRecvSize = 0;
	static   Socket::Ptr  GetSocketPtrByStreamID(std::string sStreamID);
	static   bool  IsUdpStreamID(std::string sStreamID);
	static  Socket::Ptr GetSocketPtrByDestIPPort(std::string sDestIP, int nDestPort, bool bUdp);
	static  RtpProcess::Ptr GetRtpProcessPtrPtrByDestIPPort(std::string sDestIP, int nDestPort, bool bUdp);
public:
    void SetAppLayerDataHelper(std::shared_ptr< IAppLayerDataHelper>pHelper) {
        m_pAppLayerDataHelper = pHelper;
    }
    std::shared_ptr< IAppLayerDataHelper> GetAppLayerDataHelper()
    {
        return m_pAppLayerDataHelper;
    }
protected:
    std::shared_ptr< IAppLayerDataHelper>m_pAppLayerDataHelper = nullptr;
    std::shared_ptr<CUnAuthorRtpDataDealer> m_pUnAUthorRtpDataDealer = nullptr;
};

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_RTPSESSION_H
