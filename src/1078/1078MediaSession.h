/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078_SESSION_H
#define CMICT_MEDIAKIT_1078_SESSION_H

#if defined(ENABLE_1078)

#include "Network/TcpSession.h"
#include "1078MediaSplitter.h"
#include "1078MediaProcess.h"
#include "Util/TimeTicker.h"
#include"AppLayerDataDef/UnAuthorRtpDataDealer.h"
namespace mediakit{

class C1078MediaSession : public toolkit::Session, public C1078MediaSplitter, public MediaSourceEvent {
	using Ptr = std::shared_ptr<C1078MediaSession>;
public:
    static const std::string kStreamID;
    static const std::string kIsUDP;
    static const std::string kSSRC;

    C1078MediaSession(const toolkit::Socket::Ptr &sock);
    ~C1078MediaSession() override;
    void onRecv(const toolkit::Buffer::Ptr &) override;
    void onError(const toolkit::SockException &err) override;
    void onManager() override;
    void attachServer(const toolkit::Server &server) override;

protected:
    // 通知其停止推流
    bool close(MediaSource &sender,bool force) override;
    // 观看总人数
    int totalReaderCount(MediaSource &sender) override;
    // 收到Jtt1078回调
    void onJtt1078Packet(const char *data, size_t len) override;

    const char *onSearchPacketTail(const char *data, size_t len) override;
		void OnJtt1078CheckError();
public:
	bool SetProperty(int nPID, void *pData, int nSize);
	bool GetProperty(int nPID, void *pData, int nSize);
    C1078MediaProcess::Ptr GetJtt1078Process();
private:
    bool _is_udp = false;
    bool _is_dynamic_server = false;

    bool _search_jtt1078 = false;
    bool _search_jtt1078_finished = false;
    uint32_t _ssrc = 0;
    toolkit::Ticker _ticker;
    std::string _stream_id;
    struct sockaddr_storage _addr;
    C1078MediaProcess::Ptr _process;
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
	static  C1078MediaProcess::Ptr GetRtpProcessPtrPtrByDestIPPort(std::string sDestIP, int nDestPort, bool bUdp);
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
    C1078MediaVersionGuess   m_jtt1078VersionGuess;
};

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_RTPSESSION_H
