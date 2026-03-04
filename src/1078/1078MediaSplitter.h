/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078MEDIASPLITTER_H
#define CMICT_MEDIAKIT_1078MEDIASPLITTER_H

#if defined(ENABLE_1078)
#include "Http/HttpRequestSplitter.h"
#include "1078ProtocolDef.h"
namespace mediakit{

	bool isJtt1078Packet(const char* buf, size_t size);
class 	C1078MediaVersionGuess
{
public:
	C1078MediaVersionGuess();
	~C1078MediaVersionGuess();
	void InputData(void* pData, int nSize);
	E_JTT_1078_VERSION  m_eJtt1078MediaVersion = E_JTT_1078_VERSION_UNKOWN;
	char* m_pDataBuffer = nullptr;
	int    m_nBufDataSize = 0;

};
class C1078MediaSplitter : public HttpRequestSplitter{
public:
    C1078MediaSplitter();
    ~C1078MediaSplitter() override;
	//在缓存中查找1078标志 0x30 ,0x31 ,0x63, 0x64 
    static char* Find1078HeadFromBuffer(char* pData, int nLength);
	 
protected:
    /**
     * 收到rtp包回调
     * @param data RTP包数据指针
     * @param len RTP包数据长度
     */
    virtual void onJtt1078Packet(const char *data, size_t len) = 0;
	virtual void On1078MediaCheckError() {};
protected:
    ssize_t onRecvHeader(const char *data, size_t len) override;
    const char *onSearchPacketTail(const char *data, size_t len) override;
    const char *onSearchPacketTail_l(const char *data, size_t len);

private:
    bool _is_ehome = false;
    size_t _offset = 0; protected:
	E_JTT_1078_VERSION  m_eJtt1078MediaVersion = E_JTT_1078_VERSION_UNKOWN;
};

}//namespace mediakit
#endif//defined(ENABLE_RTPPROXY)
#endif //CMICT_MEDIAKIT_RTPSPLITTER_H
