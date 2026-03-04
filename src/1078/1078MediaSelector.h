/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_1078SELECTOR_H
#define CMICT_MEDIAKIT_1078SELECTOR_H

#if defined(ENABLE_1078)
#include <stdint.h>
#include <mutex>
#include <unordered_map>
#include "1078MediaProcess.h"
#include "Common/MediaSource.h"

namespace mediakit{

class C1078MediaSelector;
class C1078MediaProcessHelper : public MediaSourceEvent , public std::enable_shared_from_this<C1078MediaProcessHelper> {
public:
    typedef std::shared_ptr<C1078MediaProcessHelper> Ptr;
    C1078MediaProcessHelper(const std::string &stream_id, const std::weak_ptr<C1078MediaSelector > &parent);
    ~C1078MediaProcessHelper();
    void attachEvent();
    C1078MediaProcess::Ptr & getProcess();

protected:
    // 通知其停止推流
    bool close(MediaSource &sender,bool force) override;
    // 观看总人数
    int totalReaderCount(MediaSource &sender) override;

private:
    std::weak_ptr<C1078MediaSelector > _parent;
    C1078MediaProcess::Ptr _process;
    std::string _stream_id;
	sockaddr m_sockAddr;
};

class C1078MediaSelector : public std::enable_shared_from_this<C1078MediaSelector>{
public:
    C1078MediaSelector();
    ~C1078MediaSelector();

    static bool getSSRC(const char *data,size_t data_len, uint32_t &ssrc);
    static C1078MediaSelector&Instance();

    /**
     * 清空所有对象
     */
    void clear();

    /**
     * 输入多个1078流，根据ssrc分流
     * @param sock 本地socket
     * @param data 收到的数据
     * @param data_len 收到的数据长度
     * @param addr 1078流源地址
     * @param dts_out 解析出最新的dts
     * @return 是否成功
     */
    bool inputJtt1078MediaData(const toolkit::Socket::Ptr &sock, const char *data, size_t data_len,
                  const struct sockaddr *addr, uint32_t *dts_out = nullptr);

    /**
     * 获取一个1078处理器
     * @param stream_id 流id
     * @param makeNew 不存在时是否新建
     * @return 1078处理器
     */
    C1078MediaProcess::Ptr getProcess(const string &stream_id, bool makeNew, Socket::Ptr  sock =nullptr, sockaddr *pRemoteAddr = nullptr);
    C1078MediaProcess::Ptr  getProcessBySSRC(unsigned int unSSRC);
    /**
     * 删除1078处理器
     * @param stream_id 流id
     * @param ptr 1078处理器指针
     */
    void delProcess(const std::string &stream_id, const C1078MediaProcess*ptr);

private:
    void onManager();
    void createTimer();

private:
    toolkit::Timer::Ptr _timer;
    std::recursive_mutex _mtx_map;
    std::unordered_map<std::string, C1078MediaProcessHelper::Ptr> _map_1078_process;
};

}//namespace mediakit
#endif//defined(ENABLE_1078PROXY)
#endif //CMICT_MEDIAKIT_1078SELECTOR_H
