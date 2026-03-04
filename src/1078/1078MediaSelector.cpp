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
#include <stddef.h>
#include "1078MediaSelector.h"
#include "1078MediaSplitter.h"

using namespace std;
using namespace toolkit;

namespace mediakit{

INSTANCE_IMP(C1078MediaSelector);

void C1078MediaSelector::clear(){
    lock_guard<decltype(_mtx_map)> lck(_mtx_map);
    _map_1078_process.clear();
}


bool C1078MediaSelector::inputJtt1078MediaData(const Socket::Ptr &sock, const char *data, size_t data_len,
                           const struct sockaddr *addr,uint32_t *dts_out) {
    uint32_t ssrc = 0;
    /*if (!getSSRC(data, data_len, ssrc)) {
        WarnL << "get ssrc from 1078 failed:" << data_len;
        return false;
    }
    //auto process = getProcess(printSSRC(ssrc), true);
    C1078MediaProcess::Ptr process = nullptr;
	  GET_CONFIG(int, nOpen1078SSRCMutexDeal, General::kOpen1078SSRCMutexDeal);
		if (nOpen1078SSRCMutexDeal)
			process = getProcess(SockUtil::printIPPortAndSSRC(addr, ssrc), true, sock, (sockaddr *)addr);
		else
			process = getProcess(printSSRC(  ssrc), true, sock, (sockaddr *)addr);

    if (process) {
        try {
            {
                return process->inputJtt1078MediaData(true, sock, data, data_len, addr, dts_out);
            }
        } catch (...) {
			if (nOpen1078SSRCMutexDeal)
				delProcess(SockUtil::printIPPortAndSSRC(addr, ssrc), process.get());
			else
				delProcess(printSSRC(ssrc), process.get());
            throw;
        }
    }*/
    return false;
}

bool C1078MediaSelector::getSSRC(const char *data, size_t data_len, uint32_t &ssrc){
    if (data_len < 12) {
        return false;
    }
    uint32_t *ssrc_ptr = (uint32_t *) (data + 8);
    ssrc = ntohl(*ssrc_ptr);
    return true;
}
static unsigned int 		PortFromAddr(sockaddr*pAddr)
{
	sockaddr_in *pAddr4 = (sockaddr_in*)pAddr;
 
	return ntohs(pAddr4->sin_port);
}
 
static string		IPFromAddr(sockaddr*pAddr)
{
	sockaddr_in *pAddr4 = (sockaddr_in*)pAddr;
	unsigned long ulIP = pAddr4->sin_addr.s_addr;
	unsigned char *p = (unsigned char *)&ulIP;
	char szIP[36];
	memset(szIP, 0, sizeof(szIP));
	sprintf(szIP, "%d.%d.%d.%d", (int)p[0], (int)p[1], (int)p[2], (int)p[3]);
	return szIP;
}
 

C1078MediaProcess::Ptr C1078MediaSelector::getProcess(const string &stream_id, bool makeNew, Socket::Ptr  sock, sockaddr *pRemoteAddr) {
    lock_guard<decltype(_mtx_map)> lck(_mtx_map);
    auto it = _map_1078_process.find(stream_id);
    if (it == _map_1078_process.end() && !makeNew) {
        return nullptr;
    }
	InfoL << " make a new C1078MediaProcess streamid " << stream_id << " bmake new " << makeNew;
    C1078MediaProcessHelper::Ptr &ref = _map_1078_process[stream_id];
    if (!ref) 
	{
		if (sock&&pRemoteAddr)
		{
			 
			std::string sLocalIP = sock->get_local_ip();
			std::string sRemoteIP = IPFromAddr(pRemoteAddr);

			unsigned int unLocalPort = sock->get_local_port();
			unsigned int unRemotePort = PortFromAddr(pRemoteAddr);

			InfoL << " make a new C1078MediaProcess streamid " << stream_id << " bmake new " << makeNew << " local ip port "<< sLocalIP <<"_"<< unLocalPort<<" remote IP port " << sRemoteIP << "_" << unRemotePort;
		}
		else
			InfoL << " make a new C1078MediaProcess streamid " << stream_id << " bmake new " << makeNew  ;
		ref = std::make_shared<C1078MediaProcessHelper>(stream_id, shared_from_this() );
		ref->attachEvent();
		createTimer();
    }
    return ref->getProcess();
}

void C1078MediaSelector::createTimer() {
    if (!_timer) {
        //创建超时管理定时器
        weak_ptr<C1078MediaSelector> weakSelf = shared_from_this();
        _timer = std::make_shared<Timer>(2.0f, [weakSelf] {
            auto strongSelf = weakSelf.lock();
            if (!strongSelf) {
                return false;
            }
            strongSelf->onManager();
            return true;
        }, EventPollerPool::Instance().getPoller());
    }
}

void C1078MediaSelector::delProcess(const string &stream_id,const C1078MediaProcess *ptr) {
    C1078MediaProcess::Ptr process;
    {
        lock_guard<decltype(_mtx_map)> lck(_mtx_map);
        auto it = _map_1078_process.find(stream_id);
        if (it == _map_1078_process.end()) {
            return;
        }
        if (it->second->getProcess().get() != ptr) {
            return;
        }
        process = it->second->getProcess();
        _map_1078_process.erase(it);
    }
    process->onDetach();
}

void C1078MediaSelector::onManager() {
    List<C1078MediaProcess::Ptr> clear_list;
    {
        lock_guard<decltype(_mtx_map)> lck(_mtx_map);
        for (auto it = _map_1078_process.begin(); it != _map_1078_process.end();) {
            if (it->second->getProcess()->alive()) {
                ++it;
                continue;
            }
            WarnL << "C1078MediaProcess timeout:" << it->first;
            clear_list.emplace_back(it->second->getProcess());
            it = _map_1078_process.erase(it);
        }
    }

    clear_list.for_each([](const C1078MediaProcess::Ptr &process) {
        process->onDetach();
    });
}

C1078MediaSelector::C1078MediaSelector() {
}

C1078MediaSelector::~C1078MediaSelector() {
}

C1078MediaProcessHelper::C1078MediaProcessHelper(const string &stream_id, const weak_ptr<C1078MediaSelector> &parent) {
    _stream_id = stream_id;
    _parent = parent;
    _process = std::make_shared<C1078MediaProcess>(stream_id);
}

C1078MediaProcessHelper::~C1078MediaProcessHelper() {
}

void C1078MediaProcessHelper::attachEvent() {
    _process->setListener(shared_from_this());
}

bool C1078MediaProcessHelper::close(MediaSource &sender, bool force) {
    //此回调在其他线程触发
    if (!_process || (!force && _process->getTotalReaderCount())) {
        return false;
    }
    auto parent = _parent.lock();
    if (!parent) {
        return false;
    }
    parent->delProcess(_stream_id, _process.get());
    WarnL << "close media:" << sender.getSchema() << "/" << sender.getVhost() << "/" << sender.getApp() << "/" << sender.getId() << " " << force;
    return true;
}

int C1078MediaProcessHelper::totalReaderCount(MediaSource &sender) {
    return _process ? _process->getTotalReaderCount() : sender.totalReaderCount();
}

C1078MediaProcess::Ptr &C1078MediaProcessHelper::getProcess() {
    return _process;
}

}//namespace mediakit
#endif//defined(ENABLE_1078PROXY)