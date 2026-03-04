/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078SENDER_H
#define CMICT_MEDIAKIT_1078SENDER_H
#if defined(ENABLE_1078)
#include "1078Encoder.h"
#include "Extension/CommonRtp.h"

namespace mediakit{

//rtp发送客户端，支持发送GB28181协议
class C1078Sender : public MediaSinkInterface, public std::enable_shared_from_this<C1078Sender>{
public:
    typedef std::shared_ptr<C1078Sender> Ptr;

    C1078Sender(toolkit::Socket::Ptr _socket= NULL);
    ~C1078Sender() override/* = default*/;

    /**
     * 开始发送ps-rtp包
     * @param args 发送参数
     * @param cb 连接目标端口是否成功的回调
     */
    void startSend(const MediaSourceEvent::SendRtpArgs &args, const std::function<void(uint16_t local_port, const toolkit::SockException &ex)> &cb);

    /**
     * 输入帧数据
     */
    bool inputFrame(const Frame::Ptr &frame) override;

    /**
     * 添加track，内部会调用Track的clone方法
     * 只会克隆sps pps这些信息 ，而不会克隆Delegate相关关系
     * @param track
     */
    virtual bool addTrack(const Track::Ptr & track) override;

    /**
     * 添加所有Track完毕
     */
    virtual void addTrackCompleted() override;

    /**
     * 重置track
     */
    virtual void resetTracks() override;

private:
    //合并写输出
    void onFlushRtpList(std::shared_ptr<toolkit::List<toolkit::Buffer::Ptr> > rtp_list);
    //udp/tcp连接成功回调
    void onConnect();
    //异常断开socket事件
    void onErr(const toolkit::SockException &ex, bool is_connect = false);

private:
    bool _is_connect = false;
    MediaSourceEvent::SendRtpArgs _args;
    toolkit::Socket::Ptr _socket;
	bool m_bNewCreate = false;
    toolkit::EventPoller::Ptr _poller;
    toolkit::Timer::Ptr _connect_timer;
    MediaSinkInterface::Ptr _interface;
public:
	struct sockaddr_storage m_addrPeer;
	int  m_nAddrSize = 0;
	int  m_nTotalConSuccCount = 0;
	int  m_nTotalConFailCount = 0;
	long long m_llTotalSendSize=0;
	int  m_nCoutinueConFailCount= 0;
	//对象个数统计
	toolkit::ObjectStatistic<C1078Sender> _statistic;
	using SEND_ERROR_CB = std::function<void(uint16_t local_port, MediaSourceEvent::SendRtpArgs &args, const toolkit::SockException &ex, const std::string &)>;
	SEND_ERROR_CB  m_SendErrorCB=nullptr;
public:
	void  SetSendErrorCB(C1078Sender::SEND_ERROR_CB  cb);

};

}//namespace mediakit
#endif// defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_RTPSENDER_H
