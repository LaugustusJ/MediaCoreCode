/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#if defined(ENABLE_1078)
#include "Util/uv_errno.h"
#include "1078MediaServer.h"
 #include "1078MediaSelector.h"
//#include "Rtcp/RtcpContext.h"

using namespace std;
using namespace toolkit;

namespace mediakit{

C1078MediaServer::C1078MediaServer() {}

C1078MediaServer::~C1078MediaServer() {
    if(_on_clearup){
        _on_clearup();
    }
}

 

void C1078MediaServer::start(uint16_t local_port, const string &stream_id, bool enable_tcp, const char *local_ip, bool re_use_port, uint32_t ssrc) {
    //创建udp服务器
    Socket::Ptr Jtt1078_socket = Socket::createSocket(nullptr, true);
    Socket::Ptr rtcp_socket = Socket::createSocket(nullptr, true);
    if (local_port == 0) {
        //随机端口，Jtt1078端口采用偶数
        auto pair = std::make_pair(Jtt1078_socket, rtcp_socket);
        makeSockPair(pair, local_ip, re_use_port);
    } else if (!Jtt1078_socket->bindUdpSock(local_port, local_ip, re_use_port)) {
        //用户指定端口
        throw std::runtime_error(StrPrinter << "创建jtt 1078端口 " << local_ip << ":" << local_port << " 失败:" << get_uv_errmsg(true));
    } else if (!rtcp_socket->bindUdpSock(Jtt1078_socket->get_local_port() + 1, local_ip, re_use_port)) {
        // rtcp端口
        throw std::runtime_error(StrPrinter << "创建rtcp端口 " << local_ip << ":" << Jtt1078_socket->get_local_port() + 1 << " 失败:" << get_uv_errmsg(true));
    }

    //设置udp socket读缓存
    SockUtil::setRecvBuf(Jtt1078_socket->rawFD(), 4 * 1024 * 1024);
	int bIsDynaServer = stream_id.empty()?false:true;
	//TODO SetProperty(PID_IS_DYNAMIC_Jtt1078_SERVER, &bIsDynaServer, sizeof(int));
    TcpServer::Ptr tcp_server;
	
    if (enable_tcp) {
        //创建tcp服务器
        tcp_server = std::make_shared<TcpServer>(Jtt1078_socket->getPoller());
		//TODO tcp_server->SetProperty(PID_IS_DYNAMIC_Jtt1078_SERVER, &bIsDynaServer, sizeof(int));
        (*tcp_server)[C1078MediaSession::kStreamID] = stream_id;
        (*tcp_server)[C1078MediaSession::kIsUDP] = 0;
        (*tcp_server)[C1078MediaSession::kSSRC] = ssrc;
        tcp_server->start<C1078MediaSession>(Jtt1078_socket->get_local_port(), local_ip);
    }
 
    //创建udp服务器
    UdpServer::Ptr udp_server;
    C1078MediaProcess::Ptr process;
	
   if (!stream_id.empty()) {
        //指定了流id，那么一个端口一个流(不管是否包含多个ssrc的多个流，绑定Jtt1078源后，会筛选掉ip端口不匹配的流)
        process = C1078MediaSelector::Instance().getProcess(stream_id, true);
		

   
        Jtt1078_socket->setOnRead([Jtt1078_socket, process,   ssrc](const Buffer::Ptr &buf, struct sockaddr *addr, int addr_len) {
           
                process->inputJtt1078MediaData(true, Jtt1078_socket, buf->data(), buf->size(), addr);
                
            
        });
		//tcp_server->start<Jtt1078Session>(Jtt1078_socket->get_local_port(), local_ip);
		 
    } else {
#if 1
        //单端口多线程接收多个流，根据ssrc区分流
        udp_server = std::make_shared<UdpServer>(Jtt1078_socket->getPoller());
		//TODO udp_server->SetProperty(PID_IS_DYNAMIC_Jtt1078_SERVER, &bIsDynaServer, sizeof(int));
        (*udp_server)[C1078MediaSession::kIsUDP] = 1;
        udp_server->start<C1078MediaSession>(Jtt1078_socket->get_local_port(), local_ip);
        Jtt1078_socket = nullptr;
#else
        //单端口单线程接收多个流
        auto &ref = Jtt1078Selector::Instance();
        Jtt1078_socket->setOnRead([&ref, Jtt1078_socket](const Buffer::Ptr &buf, struct sockaddr *addr, int) {
            ref.inputJtt1078(Jtt1078_socket, buf->data(), buf->size(), addr);
        });
#endif
    }
 
    _on_clearup = [Jtt1078_socket, process, stream_id]() {
        if (Jtt1078_socket) {
            //去除循环引用
            Jtt1078_socket->setOnRead(nullptr);
        }
        if (process) {
            //删除Jtt1078处理器
            C1078MediaSelector::Instance().delProcess(stream_id, process.get());
        }
    };

    _tcp_server = tcp_server;
    _udp_server = udp_server;
    _Jtt1078_socket = Jtt1078_socket;
    _Jtt1078_process = process;
    if (_Jtt1078_process)
    {
        //TODO _Jtt1078_process->SetProperty(PID_IS_DYNAMIC_Jtt1078_SERVER, &bIsDynaServer, sizeof(int));
        
    }
   
}

void C1078MediaServer::setOnDetach(const function<void()> &cb) {
    if (_Jtt1078_process) {
        _Jtt1078_process->setOnDetach(cb);
    }
}

uint16_t C1078MediaServer::getPort() {
    return _udp_server ? _udp_server->getPort() : _Jtt1078_socket->get_local_port();
}
 
}//namespace mediakit
#endif//defined(ENABLE_Jtt1078PROXY)
