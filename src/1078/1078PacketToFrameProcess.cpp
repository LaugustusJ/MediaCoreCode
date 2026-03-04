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
#include "1078PacketToFrameProcess.h"
#include "Extension/CommonRtp.h"
#include "Extension/Factory.h"
#include "Extension/G711.h"
#include "Extension/H264Rtp.h"
#include "Extension/H265.h"
#include "Extension/Opus.h"
#include "Http/HttpTSPlayer.h"
#include "Util/File.h"
#include <cmath>
#define  MaxGB28181RtpSendVideoMediaBufferLength  1024*64 
#define  Ma1078CacheBufferLength                  1024*1024*2   //2M缓存 
#define  MaxOne1078PacketLength                   950           //1078最大1包长度 
using namespace std;
using namespace toolkit;

//long long g_llReceiveRtpBytes = 0;

namespace mediakit {

//判断是否为ts负载
static inline bool checkTS(const uint8_t *packet, size_t bytes) {
    return bytes % TS_PACKET_SIZE == 0 && packet[0] == TS_SYNC_BYTE;
}

 

///////////////////////////////////////////////////////////////////////////////////////////

C1078OPacketToFrameProcess::C1078OPacketToFrameProcess(const MediaInfo &media_info, MediaSinkInterface *sink) {
    assert(sink);
    _media_info = media_info;
    _interface = sink;

	_timer = std::make_shared<Timer>(180.0F, [&]() {

        // 乱序率
        m_fErrorSeqRate = m_llDurationRtpTotalCount.load() ? (float)m_llDurationRtpErrorSeqCount.load() / (float)m_llDurationRtpTotalCount.load() : 0.0;
        m_fErrorSeqRate = std::round(m_fErrorSeqRate * 10000) / 10000;

        // 丢包率
        m_fLostRate = m_llDurationRtpTotalCount.load() ? (float)m_llDurationRtpLostCount.load() / (float)m_llDurationRtpTotalCount.load() : 0.0;
        m_fLostRate = std::round(m_fLostRate * 10000) / 10000;

        InfoL << "streamID: " << _media_info._streamid \
            << ", m_llDurationRtpLostCount: " << m_llDurationRtpLostCount.load() \
            << ", m_llDurationRtpTotalCount: " << m_llDurationRtpTotalCount.load() \
            << ", lose rate: " << m_fLostRate \
            << ", m_llDurationRtpErrorSeqCount: " << m_llDurationRtpErrorSeqCount.load() \
            << ", error seq rate: " << m_fErrorSeqRate;
		//NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastRtpLostRate, _media_info, m_fLostRate);
        NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastStreamInfoReport, _media_info);

        m_llDurationRtpTotalCount = 0L;
        m_llDurationRtpLostCount = 0L;
        m_llDurationRtpErrorSeqCount = 0L;

		return true;
	}, nullptr);

}

C1078OPacketToFrameProcess::~C1078OPacketToFrameProcess() {}

void C1078OPacketToFrameProcess::onRtpSorted(RtpPacket::Ptr rtp) {
    
}

void C1078OPacketToFrameProcess::onRtpBeforeSorted(const RtpPacket::Ptr& rtp) {
    m_llDurationRtpTotalCount++;

	uint32_t seq = rtp->getSeq();

    if (m_llLastRtpSeq >= seq) {
        if (m_llLastRtpSeq - seq < 65000) {    // 过滤回绕
            m_llDurationRtpErrorSeqCount++;
        }
    }

    m_llLastRtpSeq = seq;
}
void C1078OPacketToFrameProcess::CheakAddAllTrack()
{
	bool bAddReady = false;
	if (_ticker.elapsedTime() >= 3000)
	{
		if (m_bAddVideoTrack && !m_bAddAudioTrack)
			bAddReady = true;
	}
	if (m_bAddVideoTrack && m_bAddAudioTrack)
		bAddReady = true;
	if (bAddReady&& !m_bNoticed)
	{
		m_bNoticed = true;
		_interface->addTrackCompleted();
	}
}
//对1078数据进行切割 
void  C1078OPacketToFrameProcess::SplitterJt1078CacheBuffer()
{
	 

	Jt1078VideoRtpPacket_T* p1078VideoHead;
	Jt1078AudioRtpPacket_T* p1078AudioHead;
	Jt1078OtherRtpPacket_T* pOtherHead;

 
 
	m_nDealedDataLength = 0;
	while (m_n1078CacheBufferLength- m_nDealedDataLength >= 4096)
	{
		p1078VideoHead = (Jt1078VideoRtpPacket_T*)(m_pNetDataCacheBuffer + m_nDealedDataLength);

		//判断标志头
		if (!(m_pNetDataCacheBuffer[m_nDealedDataLength] == 0x30 && m_pNetDataCacheBuffer[m_nDealedDataLength + 1] == 0x31 && m_pNetDataCacheBuffer[m_nDealedDataLength + 2] == 0x63 && m_pNetDataCacheBuffer[m_nDealedDataLength + 3] == 0x64))
		{
			m_nFind1078FlagPos = Find1078HeadFromCacheBuffer(m_pNetDataCacheBuffer + m_nDealedDataLength, m_n1078CacheBufferLength - m_nDealedDataLength);
			if (m_nFind1078FlagPos < 0)
			{//数据有错误，丢弃所有数据 
				m_n1078CacheBufferLength = 0;
				return;
			}
			else
			{//找到标志位置，重新定位
				m_n1078NewPosition = m_nFind1078FlagPos + m_nDealedDataLength;// m_n1078HeadFlagPos 为已经消费的数据位置、m_nFind1078FlagPos 因为丢包造成一些错乱数据 从而丢弃的数据 的新位置 
				memmove(m_pNetDataCacheBuffer, m_pNetDataCacheBuffer + m_n1078NewPosition, m_n1078CacheBufferLength - m_n1078NewPosition);
				m_n1078CacheBufferLength -= m_n1078NewPosition;

				return; //等待下一次对1078数据进行解包 
			}
		}
		//InfoL << "seq " <<ntohs( p1078VideoHead->seq);
		if (p1078VideoHead->frame_type == 0 || p1078VideoHead->frame_type == 1 || p1078VideoHead->frame_type == 2)
		{//视频
			m_nPayloadSize = ntohs(p1078VideoHead->payload_size);
			assert(m_nPayloadSize <= 950);
			if (m_nPayloadSize > 0 && m_nPayloadSize + sizeof(Jt1078VideoRtpPacket_T) + m_nDealedDataLength <= m_n1078CacheBufferLength)
			{
				

			if (m_nVideoPT == -1)
			{
						m_nVideoPT = p1078VideoHead->pt;
						m_bAddVideoTrack = true;
						if (m_nVideoPT == 98)
						{
							auto track = std::make_shared<H264Track>();
							_interface->addTrack(track);
						}
						else if (m_nVideoPT == 99)
						{
							auto track = std::make_shared<H265Track>();
							_interface->addTrack(track);
							 
						}
						else m_bAddVideoTrack  = false;
					if(m_bAddVideoTrack)
						CheakAddAllTrack();
			}
			char* pBeginPos = (char*)m_pNetDataCacheBuffer + m_nDealedDataLength + sizeof(Jt1078VideoRtpPacket_T);

			if (m_nVideoPT == 98|| m_nVideoPT == 99)//264  265
					{
					
						
						  long long llValue = ntohll(p1078VideoHead->timestamp);
						  if (1)
						  {
							  memcpy(m_p1078VideoFrameBuffer + m_n1078VideoFrameBufferLength, pBeginPos, m_nPayloadSize);
							  m_n1078VideoFrameBufferLength += m_nPayloadSize;

							  if (p1078VideoHead->packet_type == 0 || p1078VideoHead->packet_type == 2)
							  {
								  if (1)
								  {
									  //static FILE* fWrite1078File = fopen("D:\\1078.264", "wb");
									  //fwrite( m_p1078VideoFrameBuffer , m_n1078VideoFrameBufferLength, 1, fWrite1078File);
									 // fflush(fWrite1078File);

								  }
								  //InfoL << "Input Video Frame pts " << llValue << " dts " << llValue << " size " << m_n1078VideoFrameBufferLength;

								  if (m_nVideoPT == 98)
								  {
									  auto frame = std::make_shared<H264FrameNoCacheAble>((char*)m_p1078VideoFrameBuffer, m_n1078VideoFrameBufferLength, llValue, llValue,
										  prefixSize((const char*)m_p1078VideoFrameBuffer, m_n1078VideoFrameBufferLength), 0);
									  _interface->inputFrame(frame);
									  m_n1078VideoFrameBufferLength = 0;
								  }
								  else
								  {
									  auto frame = std::make_shared<H265FrameNoCacheAble>((char*)m_p1078VideoFrameBuffer, m_n1078VideoFrameBufferLength, llValue, llValue,
										  prefixSize((const char*)m_p1078VideoFrameBuffer, m_n1078VideoFrameBufferLength), 0);
									  _interface->inputFrame(frame);
									  m_n1078VideoFrameBufferLength = 0;
								  }
							  }
							  else
							  {

							  }
						  }
						  else
						  {
							  if (m_nVideoPT == 98)
							  {
								  auto frame = std::make_shared<H264FrameNoCacheAble>(pBeginPos, m_nPayloadSize, (int64_t)llValue,
									  (int64_t)llValue, prefixSize(pBeginPos, m_nPayloadSize));
								  _merger.inputFrame(frame, [this](uint32_t dts, uint32_t pts, const Buffer::Ptr& buffer, bool bHaveKeyFrame) {
									  if (m_pFIleSave)
									  {
										  fwrite(buffer->data(), 1, buffer->size(), m_pFIleSave);
										  fflush(m_pFIleSave);
									  }
									  InfoL << "Input Video Frame pts " << pts << " dts " << dts << " size " << buffer->size();
									  _interface->inputFrame(std::make_shared<FrameWrapper<H264FrameNoCacheAble> >(buffer, dts, pts, prefixSize(buffer->data(), buffer->size()), bHaveKeyFrame));
								  });
							  }
							  else
							  {
								  auto frame = std::make_shared<H265FrameNoCacheAble>(pBeginPos, m_nPayloadSize, (int64_t)p1078VideoHead->timestamp,
									  (uint32_t)p1078VideoHead->timestamp, prefixSize(pBeginPos, m_nPayloadSize));
								  //InfoL << "time value " << p1078VideoHead->timestamp;
								  _merger.inputFrame(frame, [this](uint32_t dts, uint32_t pts, const Buffer::Ptr& buffer, bool) {
									  _interface->inputFrame(std::make_shared<FrameWrapper<H265FrameNoCacheAble> >(buffer, dts, pts, prefixSize(buffer->data(), buffer->size()), 0));
								  });
							  }

						  }
						 
					}
			    m_nDealedDataLength += sizeof(Jt1078VideoRtpPacket_T) + m_nPayloadSize;
			}
			else
				break;
		}
		else if (p1078VideoHead->frame_type == 3)
		{//音频 
			Jt1078AudioRtpPacket_T* p1078AudioHead = (Jt1078AudioRtpPacket_T*)(m_pNetDataCacheBuffer + m_nDealedDataLength);
			m_nPayloadSize = ntohs(p1078AudioHead->payload_size);
			long long llValue = ntohll(p1078AudioHead->timestamp);

			if (m_nPayloadSize > 0 && m_nPayloadSize + sizeof(Jt1078AudioRtpPacket_T) + m_nDealedDataLength <= m_n1078CacheBufferLength)
			{
				if (m_nAudioPT == -1)
				{
					m_nAudioPT = p1078VideoHead->pt;
					m_bAddAudioTrack = true;
					if (m_nAudioPT == 6 || m_nAudioPT == 7)//G711_A
					{
						auto codec = m_nAudioPT == 6 ? CodecG711A : CodecG711U;
						auto track = std::make_shared<G711Track>(codec, 8000, 1, 16);
						_interface->addTrack(track);
					}
					else if (m_nAudioPT == 19)//AAC
					{
						auto track = std::make_shared<AACTrack>();
						_interface->addTrack(track);
					}
					else
						m_bAddAudioTrack = false;
					if(m_bAddAudioTrack)
						CheakAddAllTrack();
				}
				if (m_nAudioPT == 6 || m_nAudioPT == 7)//G711_A
				{
					auto codec = m_nAudioPT == 6 ? CodecG711A : CodecG711U;
					_interface->inputFrame(std::make_shared<FrameFromPtr>(codec, (char*)m_pNetDataCacheBuffer + sizeof(Jt1078AudioRtpPacket_T) + m_nDealedDataLength, m_nPayloadSize,
						 llValue, 0, 0));
				}
				else if (m_nAudioPT == 19)//AAC
				{
					_interface->inputFrame(std::make_shared<FrameFromPtr>(CodecAAC, (char*)m_pNetDataCacheBuffer + sizeof(Jt1078AudioRtpPacket_T) + m_nDealedDataLength, m_nPayloadSize,
						llValue, 0, ADTS_HEADER_LEN));
				}
				m_nDealedDataLength += sizeof(Jt1078AudioRtpPacket_T) + m_nPayloadSize;
			}
			else
			{
				break;
			}
		}
		else if (p1078VideoHead->frame_type == 4)
		{//透传数据
			Jt1078OtherRtpPacket_T* pOtherHead = (Jt1078OtherRtpPacket_T*)(m_pNetDataCacheBuffer + m_nDealedDataLength);
			m_nPayloadSize = ntohs(pOtherHead->payload_size);

			if (m_nPayloadSize > 0 && m_nPayloadSize + sizeof(Jt1078OtherRtpPacket_T) + m_nDealedDataLength <= m_n1078CacheBufferLength)
			{

				m_nDealedDataLength += sizeof(Jt1078VideoRtpPacket_T) + m_nPayloadSize;
			}
			else
			{
				break;
			}
		}
	}

	//把剩余的数据移动过来
	if (m_n1078CacheBufferLength > 0 && m_nDealedDataLength > 0)
	{
		if(m_n1078CacheBufferLength-m_nDealedDataLength > 0)
			memmove(m_pNetDataCacheBuffer, m_pNetDataCacheBuffer + m_nDealedDataLength, m_n1078CacheBufferLength- m_nDealedDataLength);
		m_n1078CacheBufferLength -= m_nDealedDataLength;
	}
}

//对1078数据进行切割 
void  C1078OPacketToFrameProcess::SplitterJt1078CacheBuffer2019()
{
 

	Jt1078VideoRtpPacket2019_T* p1078VideoHead;
	Jt1078AudioRtpPacket2019_T* p1078AudioHead;
	Jt1078OtherRtpPacket2019_T* pOtherHead;

 
}

//在缓存中查找1078标志 0x30 ,0x31 ,0x63, 0x64 
int   C1078OPacketToFrameProcess::Find1078HeadFromCacheBuffer(unsigned char* pData, int nLength)
{
	if (nLength <= 4 || pData == NULL)
		return -1;

	for (int i = 0; i < nLength - 4; i++)
	{
		if (pData[i] == 0x30 && pData[i + 1] == 0x31 && pData[i + 2] == 0x63 && pData[i + 3] == 0x64)
		{
			return i;
		}
	}
	return -2;
}

bool C1078OPacketToFrameProcess::inputJtt1078MediaData(bool, const char * pData, size_t nDataLength) {

	if (m_p1078VideoFrameBuffer == NULL)
		m_p1078VideoFrameBuffer = new unsigned char[Ma1078CacheBufferLength];
	if (m_pNetDataCacheBuffer == NULL)
		m_pNetDataCacheBuffer = new unsigned char[Ma1078CacheBufferLength];

	if (Ma1078CacheBufferLength - m_n1078CacheBufferLength >= nDataLength)
	{
		memcpy(m_pNetDataCacheBuffer + m_n1078CacheBufferLength, pData, nDataLength);
		m_n1078CacheBufferLength += nDataLength;
	}
	else
		m_n1078CacheBufferLength = 0;
	if (m_n1078CacheBufferLength)
	{
		ProcessNetData();
	}
	return 0;
}
int C1078OPacketToFrameProcess::ProcessNetData()
{
	std::lock_guard<std::mutex> lock(m_netDataLock);
	if (m_eJtt1078MediaVersion==E_JTT_1078_VERSION_2013|| m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2016)
		SplitterJt1078CacheBuffer();
	else if (m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2019)
		SplitterJt1078CacheBuffer2019();
		return 0;
	 
}
void C1078OPacketToFrameProcess::OnRtpLost(unsigned short usSeqFrom, unsigned short usSeqTo)
{
	std::string sRealstreamid = _media_info._streamid;
	std::string ApiHookstreamid= _media_info._streamid;

    if (usSeqTo > usSeqFrom)
        m_llDurationRtpLostCount += usSeqTo - usSeqFrom - 1;

	InfoL << "recv rtp lost event from" << usSeqFrom << " to " << usSeqTo<< " streamid " << ApiHookstreamid;
	GET_CONFIG(int, nRtpLostReinitDecoder, General::kRtpLostReinitPsDecoder);
	if (nRtpLostReinitDecoder)
	{
	 
	}
}
void C1078OPacketToFrameProcess::onRtpDecode(const Frame::Ptr &frame) {
    if (frame->getCodecId() != CodecInvalid) {
        //这里不是ps或ts
        _interface->inputFrame(frame);
        return;
    }

  
}

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
