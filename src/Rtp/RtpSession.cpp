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
#include "RtpSession.h"
#include "RtpSelector.h"
#include "Network/TcpServer.h"
#include "Rtsp/RtpReceiver.h"

using namespace std;
using namespace toolkit;
static std::recursive_mutex _mtx_map;
static std::unordered_map<std::string, RtpSession*> _map_rtp_session;
namespace mediakit{

const string RtpSession::kStreamID = "stream_id";
const string RtpSession::kIsUDP = "is_udp";
const string RtpSession::kSSRC = "ssrc";

void RtpSession::attachServer(const Server &server) {
    _stream_id = const_cast<Server &>(server)[kStreamID];
    _is_udp = const_cast<Server &>(server)[kIsUDP];
    _ssrc = const_cast<Server &>(server)[kSSRC];

    if (_is_udp) {
        //设置udp socket读缓存
        SockUtil::setRecvBuf(getSock()->rawFD(), 4 * 1024 * 1024);
        _statistic_udp = std::make_shared<ObjectStatistic<UdpSession> >();
    } else {
        _statistic_tcp = std::make_shared<ObjectStatistic<TcpSession> >();
    }
    if (_stream_id.length())
        _is_dynamic_server = true;
}

RtpSession::RtpSession(const Socket::Ptr &sock) : Session(sock) {
    DebugP(this);
    socklen_t addr_len = sizeof(_addr);
    int nRet = getpeername(sock->rawFD(), (struct sockaddr *)&_addr, &addr_len);
	int nPort = SockUtil::inet_port((struct sockaddr *)&_addr);
    if (m_pUnAUthorRtpDataDealer == nullptr)
        m_pUnAUthorRtpDataDealer = std::make_shared<CUnAuthorRtpDataDealer>();
}

RtpSession::~RtpSession() {
    DebugP(this);
	{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		_map_rtp_session.erase(_stream_id);
	}
    if(_process){
        RtpSelector::Instance().delProcess(_stream_id,_process.get());
    }
}
 Socket::Ptr RtpSession::GetSocketPtrByStreamID(std::string sStreamID)
{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		if (_map_rtp_session.find(sStreamID) != _map_rtp_session.end())
			return _map_rtp_session[sStreamID]->getSock();
		return NULL;
}
bool  RtpSession::IsUdpStreamID(std::string sStreamID)
{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		if (_map_rtp_session.find(sStreamID) != _map_rtp_session.end())
			return _map_rtp_session[sStreamID]->isUdp();
		return false;
}
Socket::Ptr RtpSession::GetSocketPtrByDestIPPort(std::string sDestIP,int nDestPort,bool bUdp)
{
	{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		for (auto it = _map_rtp_session.begin(); it != _map_rtp_session.end(); it++) {
			RtpSession *pSession = it->second;
			if (pSession)
			{
				std::string sIP = pSession->get_peer_ip();
				int nPort = pSession->get_peer_port();
				if (sIP == sDestIP && nPort == nDestPort)
					return pSession->getSock();
			}
		}
	}
	return NULL;
}
RtpProcess::Ptr RtpSession::GetRtpProcessPtrPtrByDestIPPort(std::string sDestIP, int nDestPort, bool bUdp)
{
	InfoL << " find rtp process input  ip port" << sDestIP.c_str() << " " << nDestPort;
	{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		for (auto it = _map_rtp_session.begin(); it != _map_rtp_session.end(); it++) {
			RtpSession *pSession = it->second;
			if (pSession)
			{
				std::string sIP = pSession->get_peer_ip();
				int nPort = pSession->get_peer_port();
				InfoL << " find rtp process cur ip port" << sIP.c_str() << " " << nPort;
				if (sIP == sDestIP && nPort == nDestPort)
					return pSession->GetRtpProcess() ;
			}
		}
	}
	return NULL;
}
void RtpSession::onRecv(const Buffer::Ptr &data) {
    if (_is_udp) 
	{
		m_llRecvSize += data->size();
        onRtpPacket(data->data(), data->size());
    }
	else
	{
		m_llRecvSize += data->size();
		RtpSplitter::input(data->data(), data->size());
	}
}

void RtpSession::onError(const SockException& err) {
    WarnL << _stream_id << " " << err.what();
    if (_process) {
        RtpSelector::Instance().delProcess(_stream_id, _process.get());
        _process = nullptr;
    }
}
void RtpSession::onTimerCheckRecvTimeOut()
{
    if (_process && !_process->alive()) // 如果RTP process 收流超时
    {
        string sErrorMsg = "receive rtp timeout streamID";
        sErrorMsg += _stream_id;
        shutdown(SockException(Err_timeout, sErrorMsg));
    }
    if (!_process && _ticker.createdTime() > 10 * 1000) // 如果持续未收到 有效数据流
    {
         shutdown(SockException(Err_timeout, "illegal connection"));
    }
}

void RtpSession::onManager() {
   /* if (_process && !_process->alive()) {
        shutdown(SockException(Err_timeout, "receive rtp timeout"));
    }

    if (!_process && _ticker.createdTime() > 10 * 1000) {
        shutdown(SockException(Err_timeout, "illegal connection"));
    }*/
 if (isDynamicServer())//  if is dynmic server will close 
   {
            onTimerCheckRecvTimeOut();
   }
   else
   {
       if (!isUdp())//if is tcp   will close 
       {
               onTimerCheckRecvTimeOut();
       }
       else//UDP 
       {
               if (_process)//valide data
               {
                  onTimerCheckRecvTimeOut();
               }
               else
               {
                   //fixed UDP recv data  
                  //   
                  
                    // continuous  & alive UnAUthorRtpData 
                    if (m_pUnAUthorRtpDataDealer->alive())
                    {
                         
                    }
                    else
                    {
                        //close session
                        onTimerCheckRecvTimeOut();
                    }
               }
       }
             
   }
}

void RtpSession::onRtpPacket(const char *data, size_t len) {
    if (!isRtp(data, len)) {
        // 忽略非rtp数据
        WarnP(this) << "Not rtp packet";
        return;
    }
    if (!_is_udp) {
        if (_search_rtp) {
            //搜索上下文期间，数据丢弃
            if (_search_rtp_finished) {
                //下个包开始就是正确的rtp包了
                _search_rtp_finished = false;
                _search_rtp = false;
            }
            return;
        }
        GET_CONFIG(uint32_t, rtpMaxSize, Rtp::kRtpMaxSize);
        if (len > 1024 * rtpMaxSize) {
            _search_rtp = true;
            WarnL << "rtp包长度异常(" << len << ")，发送端可能缓存溢出并覆盖，开始搜索ssrc以便恢复上下文";
            return;
        }
    }
    if (!_process)
    {

        //未设置ssrc时，尝试获取ssrc
        if (!_ssrc && !RtpSelector::getSSRC(data, len, _ssrc))
        {
            return;
        }
        std::string sSSRC = printSSRC(_ssrc);
        UNAUTHOR_RTPDATA_DEALER_RESULT eResult = m_pUnAUthorRtpDataDealer->DealRtpData(data, len, getSock(), (struct sockaddr *)&_addr);
        if (eResult == UNAUTHOR_RTPDATA_DEALER_RESULT_MATCH_APPLAYER_DATA)
        {
            std::shared_ptr<IAppLayerDataHelper> pHelper = m_pUnAUthorRtpDataDealer->GetAppLayerDataHelper();
            if (pHelper && _stream_id.empty())
                _stream_id =  pHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_HOOK_STREAM_ID);
        }
        else
        {
            _ssrc = 0;
            if (_stream_id.empty())
            {
                // 未指定流id就使用ssrc为流id
                //_stream_id = SockUtil::printIPPortAndSSRC((sockaddr *)&_addr, _ssrc);
            }
            return;
        }
        std::shared_ptr<IAppLayerDataHelper> pHelper = m_pUnAUthorRtpDataDealer->GetAppLayerDataHelper();
        try
        {
            _process = RtpSelector::Instance().getProcess(_stream_id, true, getSock(), (sockaddr *)&_addr);
        }
     
        catch (...)
        {
            InfoL << " create rtp process fail id " << _stream_id;
            if (!_is_udp)
            {
                // tcp情况下立即断开连接
                throw;
            }
            pHelper = nullptr;
            return;
        }
	  
        {
            lock_guard<decltype(_mtx_map)> lck(_mtx_map);
            _map_rtp_session[_stream_id] = this;
        }
        if (!_process)
            return;
        if (pHelper)
        {
            SetAppLayerDataHelper(pHelper);
            _process->SetAppLayerDataHelper(pHelper);
        }
        _process->SetNetWorkIsTcpOrUDP(!_is_udp);
        _process->setListener(dynamic_pointer_cast<RtpSession>(shared_from_this()));
    }
    try {
        uint32_t rtp_ssrc = 0;
        RtpSelector::getSSRC(data, len, rtp_ssrc);
        if (rtp_ssrc != _ssrc)
        {
            WarnP(this) << "ssrc mismatched, rtp dropped: " << rtp_ssrc << " != " << _ssrc;
            m_pUnAUthorRtpDataDealer->DealRtpData(data, len, getSock(), (struct sockaddr *)&_addr);
            return;
        }
        _process->inputRtp(false, getSock(), data, len, (struct sockaddr *)&_addr);
    } catch (RtpTrack::BadRtpException &ex) {
        if (!_is_udp) {
            WarnL << ex.what() << "，开始搜索ssrc以便恢复上下文";
            _search_rtp = true;
        } else {
            throw;
        }
    } catch (...) {
        throw;
    }
    _ticker.resetTime();
}

bool RtpSession::close(MediaSource &sender, bool force) {
    //此回调在其他线程触发
    if(!_process || (!force && _process->getTotalReaderCount())){
        return false;
    }
    string err = StrPrinter << "close media:" << sender.getSchema() << "/" << sender.getVhost() << "/" << sender.getApp() << "/" << sender.getId() << " " << force;
    safeShutdown(SockException(Err_shutdown,err));
    return true;
}

int RtpSession::totalReaderCount(MediaSource &sender) {
    //此回调在其他线程触发
    return _process ? _process->getTotalReaderCount() : sender.totalReaderCount();
}

static const char *findSSRC(const char *data, ssize_t len, uint32_t ssrc) {
    //rtp前面必须预留两个字节的长度字段
    for (ssize_t i = 2; i <= len - 4; ++i) {
        auto ptr = (const uint8_t *) data + i;
        if (ptr[0] == (ssrc >> 24) && ptr[1] == ((ssrc >> 16) & 0xFF) &&
            ptr[2] == ((ssrc >> 8) & 0xFF) && ptr[3] == (ssrc & 0xFF)) {
            return (const char *) ptr;
        }
    }
    return nullptr;
}
void RtpSession::OnRtpCheckError()
{
	_search_rtp = true;
	_remain_data_size = 0;
}
//rtp长度到ssrc间的长度固定为10
static size_t constexpr kSSRCOffset = 2 + 4 + 4;

const char *RtpSession::onSearchPacketTail(const char *data, size_t len) {
    if (!_search_rtp) {
        //tcp上下文正常，不用搜索ssrc
        return RtpSplitter::onSearchPacketTail(data, len);
    }
    if (!_process) {
        throw SockException(Err_shutdown, "ssrc未获取到，无法通过ssrc恢复tcp上下文");
    }
    //搜索第一个rtp的ssrc
    auto ssrc_ptr0 = findSSRC(data, len, _ssrc);
    if (!ssrc_ptr0) {
        //未搜索到任意rtp，返回数据不够
        return nullptr;
    }
    //这两个字节是第一个rtp的长度字段
    auto rtp_len_ptr = (ssrc_ptr0 - kSSRCOffset);
    auto rtp_len = ((uint8_t *)rtp_len_ptr)[0] << 8 | ((uint8_t *)rtp_len_ptr)[1];

    //搜索第二个rtp的ssrc
    auto ssrc_ptr1 = findSSRC(ssrc_ptr0 + rtp_len, data + (ssize_t) len - ssrc_ptr0 - rtp_len, _ssrc);
    if (!ssrc_ptr1) {
        //未搜索到第二个rtp，返回数据不够
        return nullptr;
    }

    //两个ssrc的间隔正好等于rtp的长度(外加rtp长度字段)，那么说明找到rtp
    auto ssrc_offset = ssrc_ptr1 - ssrc_ptr0;
    if (ssrc_offset == rtp_len + 2 || ssrc_offset == rtp_len + 4) {
        InfoL << "rtp搜索成功，tcp上下文恢复成功，丢弃的rtp残余数据为：" << rtp_len_ptr - data;
        _search_rtp_finished = true;
        if (rtp_len_ptr == data) {
            //停止搜索rtp，否则会进入死循环
            _search_rtp = false;
        }
        //前面的数据都需要丢弃，这个是rtp的起始
        return rtp_len_ptr;
    }
    //第一个rtp长度不匹配，说明第一个找到的ssrc不是rtp，丢弃之，我们从第二个ssrc所在rtp开始搜索
    return ssrc_ptr1 - kSSRCOffset;
}

RtpProcess::Ptr RtpSession::GetRtpProcess()
{
	return _process;
}
}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)