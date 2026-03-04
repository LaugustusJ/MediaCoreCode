/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */


#ifndef CMICT_MEDIAKIT_1078PROCESSINTERFACE_H
#define CMICT_MEDIAKIT_1078PROCESSINTERFACE_H
#if defined(ENABLE_1078)
#include <stdint.h>
#include <memory>
#include "1078ProtocolDef.h"
namespace mediakit {

class C1078ProcessInterface {
public:
    using Ptr = std::shared_ptr<C1078ProcessInterface>;
    C1078ProcessInterface() = default;
    virtual ~C1078ProcessInterface() = default;

    /**
      * 输入rtp
      * @param is_udp 是否为udp模式
      * @param data rtp数据指针
      * @param data_len rtp数据长度
      * @return 是否解析成功
      */
    virtual bool inputJtt1078MediaData(bool is_udp, const char *data, size_t data_len) = 0;

    // 丢包率
    virtual float getLostRate() = 0;
    // 乱序率
    virtual float getErrorSeqRate() = 0;
    // 获取RTP码率
    virtual int getSpeed() = 0;
    void Set1078MediaVersion(E_JTT_1078_VERSION ver) { m_eJtt1078MediaVersion = ver; }
    E_JTT_1078_VERSION Get1078MediaVersion() { return m_eJtt1078MediaVersion; }


    E_JTT_1078_VERSION  m_eJtt1078MediaVersion = E_JTT_1078_VERSION_UNKOWN;
};

}//namespace mediakit
#endif
#endif //CMICT_MEDIAKIT_PROCESSINTERFACE_H
