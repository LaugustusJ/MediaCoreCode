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
#include <string.h>
#include "1078MediaSplitter.h"
namespace mediakit{

static const char kEHOME_MAGIC[] = "\x01\x00\x01\x00";
static const int  kEHOME_OFFSET = 256;
bool isJtt1078Packet(const char* buf, size_t size) {
    if (size < 4) {
        return false;
    }
    Jt1078VideoRtpPacket_T* header = (Jt1078VideoRtpPacket_T*)buf;
    return(header->head[0] == 0x30 && header->head[1] == 0x31 && header->head[2] == 0x63 && header->head[3] == 0x64);

}
C1078MediaVersionGuess::C1078MediaVersionGuess()
{
    m_pDataBuffer = new char[1024 * 1024];
    m_nBufDataSize = 0;
}
C1078MediaVersionGuess::~C1078MediaVersionGuess()
{
    delete[]m_pDataBuffer;
    m_nBufDataSize = 0;
}
void C1078MediaVersionGuess::InputData(void* pData, int nSize)
{
    if (m_eJtt1078MediaVersion != E_JTT_1078_VERSION_UNKOWN)
        return;
    if(nSize+ m_nBufDataSize>=1024*1024)
        m_nBufDataSize = 0;

    if (m_nBufDataSize > 0)
    {
        if (!isJtt1078Packet(m_pDataBuffer, m_nBufDataSize))
        {
            m_nBufDataSize = 0;
        }
    }
    memcpy(m_pDataBuffer + m_nBufDataSize, pData, nSize);
    m_nBufDataSize += nSize;
    if (!isJtt1078Packet(m_pDataBuffer, m_nBufDataSize))
    {
        m_nBufDataSize = 0;
    }
    else
    {
        char* pBufTemp = m_pDataBuffer + 4;
        for (int i = 0; i < m_nBufDataSize - 4; i++)
        {
            if (pBufTemp[i] == 0x30 && pBufTemp[i + 1] == 0x31 && pBufTemp[i + 2] == 0x63 && pBufTemp[i + 3] == 0x64)
            {
                int nPacketSize = 0;
                pBufTemp += i;
                int nFrameSize = pBufTemp - m_pDataBuffer ;// TODO这里还有问题 因为 2019版本 音频包结构大小和 2016版视频包结构大小头部一致
                {
                    Jt1078VideoRtpPacket_T* pVPacket = (Jt1078VideoRtpPacket_T*)m_pDataBuffer;
                    nPacketSize = ntohs(pVPacket->payload_size);
                    if (m_pDataBuffer + sizeof(Jt1078VideoRtpPacket_T) + nPacketSize == pBufTemp)
                    {
                        m_eJtt1078MediaVersion = E_JTT_1078_VERSION_2016;
                        break;
                    }
                }
                {
                    Jt1078VideoRtpPacket2019_T* pVPacket = (Jt1078VideoRtpPacket2019_T*)m_pDataBuffer;
                    nPacketSize = ntohs(pVPacket->payload_size);
                    if (m_pDataBuffer + sizeof(Jt1078VideoRtpPacket2019_T) + nPacketSize == pBufTemp)
                    {
                        m_eJtt1078MediaVersion = E_JTT_1078_VERSION_2019;

                    }
                }
                {
                    Jt1078AudioRtpPacket_T* pVPacket = (Jt1078AudioRtpPacket_T*)m_pDataBuffer;
                    nPacketSize = ntohs(pVPacket->payload_size);
                    if (m_pDataBuffer + sizeof(Jt1078AudioRtpPacket_T) + nPacketSize == pBufTemp)
                    {
                        m_eJtt1078MediaVersion = E_JTT_1078_VERSION_2016;

                    }
                }
                {
                    Jt1078AudioRtpPacket2019_T* pVPacket = (Jt1078AudioRtpPacket2019_T*)m_pDataBuffer;
                    nPacketSize = ntohs(pVPacket->payload_size);
                    if (m_pDataBuffer + sizeof(Jt1078AudioRtpPacket2019_T) + nPacketSize == pBufTemp)
                    {
                        m_eJtt1078MediaVersion = E_JTT_1078_VERSION_2019;

                    }
                }
                {
                    Jt1078OtherRtpPacket_T* pVPacket = (Jt1078OtherRtpPacket_T*)m_pDataBuffer;
                    nPacketSize = ntohs(pVPacket->payload_size);
                    if (m_pDataBuffer + sizeof(Jt1078OtherRtpPacket_T) + nPacketSize == pBufTemp)
                    {
                        m_eJtt1078MediaVersion = E_JTT_1078_VERSION_2016;

                    }
                }
                {
                    Jt1078OtherRtpPacket2019_T* pVPacket = (Jt1078OtherRtpPacket2019_T*)m_pDataBuffer;
                    nPacketSize = ntohs(pVPacket->payload_size);
                    if (m_pDataBuffer + sizeof(Jt1078OtherRtpPacket2019_T) + nPacketSize == pBufTemp)
                    {
                        m_eJtt1078MediaVersion = E_JTT_1078_VERSION_2019;

                    }
                }
            }
            //pBufTemp++;
        }
       
    }
}
C1078MediaSplitter::C1078MediaSplitter() {}
C1078MediaSplitter::~C1078MediaSplitter() {}

ssize_t C1078MediaSplitter::onRecvHeader(const char *data,size_t len){
    //忽略偏移量
    data += _offset;
    len -= _offset;

     
     onJtt1078Packet(data, len);
    return 0;
}

static bool isEhome(const char *data, size_t len){
    if (len < 4) {
        return false;
    }
    return memcmp(data, kEHOME_MAGIC, sizeof(kEHOME_MAGIC) - 1) == 0;
}

const char * C1078MediaSplitter::onSearchPacketTail(const char *data, size_t len)
{
    if (len < 30)
    {
        //数据不够
        return nullptr;
    }
    if(!isJtt1078Packet(data, len))
    {
        On1078MediaCheckError();
        return nullptr;
    }
    if (m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2013|| m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2016)
    {
        Jt1078VideoRtpPacket_T* pVHeader = (Jt1078VideoRtpPacket_T*)data;
        Jt1078AudioRtpPacket_T* pAHeader = (Jt1078AudioRtpPacket_T*)data;
        Jt1078OtherRtpPacket_T* pOrtherHeader = (Jt1078OtherRtpPacket_T*)data;
        int nOffsetSize = 0;
        int nPayLoadSize = ntohs(pVHeader->payload_size);
        if (pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_V_I_FRAME || pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_V_P_FRAME || pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_V_B_FRAME)
        {
            nOffsetSize = sizeof(Jt1078VideoRtpPacket_T) + nPayLoadSize;
        }
        else if (pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_A_FRAME  )
        {
            nPayLoadSize = ntohs(pAHeader->payload_size);
            nOffsetSize = sizeof(Jt1078AudioRtpPacket_T) + nPayLoadSize;

        }
        else if (pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_ORTHER_FRAME)
        {
            nPayLoadSize = ntohs(pOrtherHeader->payload_size);

            nOffsetSize = sizeof(Jt1078OtherRtpPacket_T) + nPayLoadSize;
        }
        if (len <= nOffsetSize)
        {
            return nullptr;
        }
        if (isJtt1078Packet(data + nOffsetSize, len - nOffsetSize))
        {
            return data + nOffsetSize;
        }
        else
        {
            On1078MediaCheckError();
            return nullptr;
        }
    }
    else if (m_eJtt1078MediaVersion == E_JTT_1078_VERSION_2019)
    {
        Jt1078VideoRtpPacket2019_T* pVHeader = (Jt1078VideoRtpPacket2019_T*)data;
        Jt1078AudioRtpPacket2019_T* pAHeader = (Jt1078AudioRtpPacket2019_T*)data;
        Jt1078OtherRtpPacket2019_T* pOrtherHeader = (Jt1078OtherRtpPacket2019_T*)data;
        int nOffsetSize = 0;

        if (pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_V_I_FRAME || pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_V_P_FRAME || pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_V_B_FRAME)
        {
            nOffsetSize = sizeof(Jt1078VideoRtpPacket2019_T) + pVHeader->payload_size;
        }
        else if (pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_A_FRAME)
        {
            nOffsetSize = sizeof(Jt1078AudioRtpPacket2019_T) + pAHeader->payload_size;

        }
        else if (pVHeader->frame_type == E_JTT_1078_VERSION_FRAME_TYPE_ORTHER_FRAME)
        {

            nOffsetSize = sizeof(Jt1078OtherRtpPacket2019_T) + pOrtherHeader->payload_size;
        }
        if (nOffsetSize != 0)
        {
            if ( isJtt1078Packet(data + nOffsetSize, len - nOffsetSize))
            {
                return data + nOffsetSize;
            }
            else
            {
                On1078MediaCheckError();
                return nullptr;
            }
        }
    }
    else
    {
        On1078MediaCheckError();
        return nullptr;
    }
    
    return onSearchPacketTail_l(data, len);
}

const char * C1078MediaSplitter::onSearchPacketTail_l(const char *data, size_t len) {
    //这是rtp包
    uint16_t length = (((uint8_t *) data)[0] << 8) | ((uint8_t *) data)[1];
    if (len < (size_t)(length + 2)) {
        //数据不够
        return nullptr;
    }
	if (len < (size_t)(2+length +2+12)) {
		//数据不够
		return nullptr;
	}
	unsigned int  unSsrcBegin =*(unsigned int*)(data + 2+8);
	unsigned int unSsrcNext = *(unsigned int*)(data + 2+length +2+ 8);
	if (unSsrcNext != unSsrcBegin)
	{
        On1078MediaCheckError();
		
		return nullptr;
	}
    //返回rtp包末尾
    return data + 2 + length;
}
 char* C1078MediaSplitter::Find1078HeadFromBuffer(char* pData, int nLength)
{
    if (nLength <= 4 || pData == NULL)
        return nullptr;

    for (int i = 0; i < nLength - 4; i++)
    {
        if (pData[i] == 0x30 && pData[i + 1] == 0x31 && pData[i + 2] == 0x63 && pData[i + 3] == 0x64)
        {
            return pData + 1;
        }
    }
    return nullptr;
}
}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)