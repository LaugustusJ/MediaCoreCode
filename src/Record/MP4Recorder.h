/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef MP4MAKER_H_
#define MP4MAKER_H_

#include <mutex>
#include <memory>
#include "Player/PlayerBase.h"
#include "Util/util.h"
#include "Util/logger.h"
#include "Util/TimeTicker.h"
#include "Util/TimeTicker.h"
#include "Common/MediaSink.h"
#include "MP4Muxer.h"

namespace mediakit {

#ifdef ENABLE_MP4
class MP4Recorder : public MediaSinkInterface {
public:
    using Ptr = std::shared_ptr<MP4Recorder>;

    MP4Recorder(const std::string &path, const std::string &vhost, const std::string &app, const std::string &stream_id, size_t max_second);
    ~MP4Recorder() override;

    /**
     * 重置所有Track
     */
    void resetTracks() override;

    /**
     * 输入frame
     */
    bool inputFrame(const Frame::Ptr &frame) override;

    /**
     * 添加ready状态的track
     */
    bool addTrack(const Track::Ptr & track) override;

	/**
     * 获取mp4文件存储路径
     */
	std::string getRecordMp4FilePath()
	{
		return _info.file_path;
	}

	/**
     * 获取mp4文件当前视频时长
     */
	uint64_t getMp4Duration()
	{
		return _mp4_duration;
	}
protected:
    virtual   void SetAppLayerDataHelper(std::shared_ptr< IAppLayerDataHelper>pHelper)
    {
        m_pAppLayerDataHelper = pHelper;
        if (m_pAppLayerDataHelper)
        {
      
            _info.recodrInfoAppLayerData.sDeviceID = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
            _info.recodrInfoAppLayerData.sChannelID = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
            _info.recodrInfoAppLayerData.sCallId     = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
            _info.recodrInfoAppLayerData.eRecrodReason = (E_MEDIA_RECORD_REASON)m_pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_REASON);
            


            _info.recodrInfoAppLayerData.sStartTime = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_START_TIME);
            _info.recodrInfoAppLayerData.sEndTime = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_END_TIME);
            _info.recodrInfoAppLayerData.sRecordId = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_RECORD_ID);
            _info.recodrInfoAppLayerData.sDevName = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_NAME);
            _info.recodrInfoAppLayerData.sChannelName = m_pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_NAME);
        
 

        }
    }
private:
    void createFile();
    void closeFile();
    void asyncClose();

private:
    bool _have_video = false;
    size_t _max_second;
    std::string _folder_path;
    std::string _full_path;
    std::string _full_path_tmp;
    RecordInfo _info;
    MP4Muxer::Ptr _muxer;
    std::list<Track::Ptr> _tracks;
    uint64_t _last_dts = 0;

	uint64_t _mp4_duration = 0;      //mp4文件时长
};

#endif ///ENABLE_MP4

} /* namespace mediakit */

#endif /* MP4MAKER_H_ */
