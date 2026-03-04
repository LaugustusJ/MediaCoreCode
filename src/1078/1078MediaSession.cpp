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
#include "1078MediaSession.h"
#include "1078MediaSelector.h"
#include "Network/TcpServer.h"
#include <iomanip>
using namespace std;
using namespace toolkit;
static std::recursive_mutex _mtx_map;
static std::unordered_map<std::string, C1078MediaSession*> _map_rtp_session;
namespace mediakit{

const string C1078MediaSession::kStreamID = "stream_id";
const string C1078MediaSession::kIsUDP = "is_udp";
const string C1078MediaSession::kSSRC = "ssrc";

void C1078MediaSession::attachServer(const Server &server) {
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

C1078MediaSession::C1078MediaSession(const Socket::Ptr &sock) : Session(sock) {
    DebugP(this);
    socklen_t addr_len = sizeof(_addr);
    int nRet = getpeername(sock->rawFD(), (struct sockaddr *)&_addr, &addr_len);
	int nPort = SockUtil::inet_port((struct sockaddr *)&_addr);
    if (m_pUnAUthorRtpDataDealer == nullptr)
        m_pUnAUthorRtpDataDealer = std::make_shared<CUnAuthorRtpDataDealer>();
}

C1078MediaSession::~C1078MediaSession() {
    DebugP(this);
	{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		_map_rtp_session.erase(_stream_id);
	}
    if(_process){
        //RtpSelector::Instance().delProcess(_stream_id,_process.get());
    }
}
 Socket::Ptr C1078MediaSession::GetSocketPtrByStreamID(std::string sStreamID)
{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		if (_map_rtp_session.find(sStreamID) != _map_rtp_session.end())
			return _map_rtp_session[sStreamID]->getSock();
		return NULL;
}
bool  C1078MediaSession::IsUdpStreamID(std::string sStreamID)
{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		if (_map_rtp_session.find(sStreamID) != _map_rtp_session.end())
			return _map_rtp_session[sStreamID]->isUdp();
		return false;
}
Socket::Ptr C1078MediaSession::GetSocketPtrByDestIPPort(std::string sDestIP,int nDestPort,bool bUdp)
{
	{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		for (auto it = _map_rtp_session.begin(); it != _map_rtp_session.end(); it++) {
			C1078MediaSession *pSession = it->second;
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
C1078MediaProcess::Ptr C1078MediaSession::GetRtpProcessPtrPtrByDestIPPort(std::string sDestIP, int nDestPort, bool bUdp)
{
	InfoL << " find rtp process input  ip port" << sDestIP.c_str() << " " << nDestPort;
	{
		lock_guard<decltype(_mtx_map)> lck(_mtx_map);
		for (auto it = _map_rtp_session.begin(); it != _map_rtp_session.end(); it++) {
			C1078MediaSession *pSession = it->second;
			if (pSession)
			{
				std::string sIP = pSession->get_peer_ip();
				int nPort = pSession->get_peer_port();
				InfoL << " find Jtt1078 process cur ip port" << sIP.c_str() << " " << nPort;
				if (sIP == sDestIP && nPort == nDestPort)
					return pSession->GetJtt1078Process() ;
			}
		}
	}
	return NULL;
}
void C1078MediaSession::onRecv(const Buffer::Ptr &data) {
	if (m_eJtt1078MediaVersion == E_JTT_1078_VERSION_UNKOWN)
	{
		m_jtt1078VersionGuess.InputData(data->data(), data->size());
		m_eJtt1078MediaVersion = m_jtt1078VersionGuess.m_eJtt1078MediaVersion;
	}
	if (m_eJtt1078MediaVersion == E_JTT_1078_VERSION_UNKOWN)
	{
		return;
	}
    //到这里应当已经得到了jtt版本信息
    if (_is_udp) 
	{
		m_llRecvSize += data->size();
        onJtt1078Packet(data->data(), data->size());
    }
	else
	{
		m_llRecvSize += data->size();
		C1078MediaSplitter::input(data->data(), data->size());
	}
}

void C1078MediaSession::onError(const SockException& err) {
    WarnL << _stream_id << " " << err.what();
    if (_process) {
       // Jtt1078Selector::Instance().delProcess(_stream_id, _process.get());
        _process = nullptr;
    }
}
void C1078MediaSession::onTimerCheckRecvTimeOut()
{
    if (_process && !_process->alive()) // 如果Jtt1078 process 收流超时
    {
        string sErrorMsg = "receive Jtt1078 timeout streamID";
        sErrorMsg += _stream_id;
        shutdown(SockException(Err_timeout, sErrorMsg));
    }
    if (!_process && _ticker.createdTime() > 10 * 1000) // 如果持续未收到 有效数据流
    {
         shutdown(SockException(Err_timeout, "illegal connection"));
    }
}

void C1078MediaSession::onManager() {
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
                  
                    // continuous  & alive UnAUthorJtt1078Data 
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
static std::string ConvertHexArrayToString(const unsigned char *hexArray,int nLen) {
    std::ostringstream result;
    if (hexArray[0] != 0x00) { // 确保不为空
        result << static_cast<int>(hexArray[0]); // 转换为整数
    }
    else {
        result << ""; // 如果是 0x00，按需返回空或者无需添加
    }
    for (size_t i = 1; i < nLen; ++i) { // 从第二个字节开始输出
        result << std::setw(2) << std::setfill('0') << std::hex << static_cast<int>(hexArray[i]);
    }
    return result.str(); // 返回最终拼接的字符串
}
void C1078MediaSession::onJtt1078Packet(const char *data, size_t len)
{
	 
    if (!isJtt1078Packet(data, len))
	{
        // 忽略非Jtt1078数据
        WarnP(this) << "Not Jtt1078 packet";
        return;
    }
    if (_stream_id.length() == 0)
    {
        if (m_jtt1078VersionGuess.m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2013 || m_jtt1078VersionGuess.m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2016)
        {
            std::ostringstream result;
           
            Jt1078VideoRtpPacket_T* pHead = (Jt1078VideoRtpPacket_T*)data;
            result << pHead->ch;
            _stream_id = ConvertHexArrayToString(pHead->sim, 6) + "_" + ConvertHexArrayToString((const unsigned char* ) &pHead->ch,1);
        }
        else if (m_jtt1078VersionGuess.m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2019)
        {
            Jt1078VideoRtpPacket2019_T* pHead = (Jt1078VideoRtpPacket2019_T*)data;
            _stream_id = ConvertHexArrayToString(pHead->sim, 10);
        }
    }
    if (!_is_udp)
	{
        if (_search_jtt1078)
		{
            //搜索上下文期间，数据丢弃
            if (_search_jtt1078_finished) {
                //下个包开始就是正确的rtp包了
                _search_jtt1078_finished = false;
                _search_jtt1078 = false;
            }
            return;
        }
        GET_CONFIG(uint32_t, rtpMaxSize, Rtp::kRtpMaxSize);
        if (len > 1024 * rtpMaxSize) {
            _search_jtt1078 = true;
            WarnL << "jtt1078 包长度异常(" << len << ")，发送端可能缓存溢出并覆盖，开始搜索ssrc以便恢复上下文";
            return;
        }
    }
    if (!_process)
    {

        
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
             
        }
        if (_stream_id.length() == 0)
            _stream_id = "123";
        std::shared_ptr<IAppLayerDataHelper> pHelper = m_pUnAUthorRtpDataDealer->GetAppLayerDataHelper();
        try
        {
            _process = C1078MediaSelector::Instance().getProcess(_stream_id, true, getSock(), (sockaddr *)&_addr);
            _process->Set1078MediaVersion(m_eJtt1078MediaVersion);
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
        _process->setListener(dynamic_pointer_cast<C1078MediaSession>(shared_from_this()));
    }
    try
    {
        
        _process->inputJtt1078MediaData(false, getSock(), data, len, (struct sockaddr *)&_addr);
    } 
	 
	catch (...) 
	{
        throw;
    }
    _ticker.resetTime();
}

bool C1078MediaSession::close(MediaSource &sender, bool force) {
    //此回调在其他线程触发
    if(!_process || (!force && _process->getTotalReaderCount())){
        return false;
    }
    string err = StrPrinter << "close media:" << sender.getSchema() << "/" << sender.getVhost() << "/" << sender.getApp() << "/" << sender.getId() << " " << force;
    safeShutdown(SockException(Err_shutdown,err));
    return true;
}

int C1078MediaSession::totalReaderCount(MediaSource &sender) {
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
void C1078MediaSession::OnJtt1078CheckError()
{
	_search_jtt1078 = true;
	_remain_data_size = 0;
}
//rtp长度到ssrc间的长度固定为10
static size_t constexpr kSSRCOffset = 2 + 4 + 4;

const char *C1078MediaSession::onSearchPacketTail(const char *data, size_t len) {
    if (!_search_jtt1078) {
        //tcp上下文正常，不用搜索ssrc
        return C1078MediaSplitter::onSearchPacketTail(data, len);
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
        _search_jtt1078_finished = true;
        if (rtp_len_ptr == data) {
            //停止搜索rtp，否则会进入死循环
            _search_jtt1078 = false;
        }
        //前面的数据都需要丢弃，这个是rtp的起始
        return rtp_len_ptr;
    }
    //第一个rtp长度不匹配，说明第一个找到的ssrc不是rtp，丢弃之，我们从第二个ssrc所在rtp开始搜索
    return ssrc_ptr1 - kSSRCOffset;
}

C1078MediaProcess::Ptr C1078MediaSession::GetJtt1078Process()
{
	return _process;
}
//对1078数据进行切割 

}//namespace mediakit
#endif//defined(ENABLE_1078)