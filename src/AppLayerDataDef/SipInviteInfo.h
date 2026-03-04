#pragma once

enum E_MEDIA_CREATE_REASON
{
    E_MEDIA_CREATE_REASON_UNKOWN = -1,
    E_MEDIA_CREATE_REASON_NORMAL_CALL,
    E_MEDIA_CREATE_REASON_DIALING_TEST,
};
enum E_APPLAYERDATA_TYPE
{
    E_APPLAYERDATA_TYPE_NONE = -1,
    E_APPLAYERDATA_TYPE_SIP_INVITE_INFO = 0,

};
enum E_MEDIA_RECORD_REASON
{
    E_MEDIA_RECORD_REASON_UNKOWN = 0,
    E_MEDIA_RECORD_REASON_AI_ALARM=1,
    E_MEDIA_RECORD_REASON_YANGGUANG_CAIGOU=2,

};
struct _tagAppLayerDataBase
{
    E_APPLAYERDATA_TYPE  m_eAppLayerDataType = E_APPLAYERDATA_TYPE_NONE;
};
struct _tagRecordInfoAppLayerData
{
    E_MEDIA_RECORD_REASON   eRecrodReason = E_MEDIA_RECORD_REASON_UNKOWN;
    std::string  sStartTime;
    std::string  sEndTime;
    std::string  sRecordId;
    std::string  sName;

    std::string sChannelID;
    std::string sDeviceID;
    std::string sDevName;
    std::string sChannelName;
    std::string sCallId;

};
struct _tagSipInviteInfo:public _tagAppLayerDataBase
{
    _tagSipInviteInfo()
    {
        m_eAppLayerDataType = E_APPLAYERDATA_TYPE_SIP_INVITE_INFO;
    }
    std::string sSSRCInvite_Dec;
    std::string sSSRCACK_Dec;

    std::string sSSRCInvite_Hex;
    std::string sSSRCACK_Hex;


    std::string sChannelID;
    std::string sDeviceID;
    std::string sAllValueInStorage;
    std::string sType;// live playback download audio_talk
    std::string sKeyInStorage;
    std::string sDevName;
    std::string sChannelName;
    std::string sCallId;
    bool m_bEncode = false;
    bool m_bUsed = false;
    std::string  serverIPPort;
    std::string sApiHookStreamID;
    int64_t  llLastUpdateTime = 0;
    int64_t nNoReaderDelayTime = 18000;
    int64_t  llLastUpdateTimeMs = 0;
    E_MEDIA_CREATE_REASON  callReason = E_MEDIA_CREATE_REASON_NORMAL_CALL;
    bool bRecordVideo = 0;
    E_MEDIA_RECORD_REASON   eRecrodReason = E_MEDIA_RECORD_REASON_UNKOWN;
    int    nRecordSecond = 180;
    _tagRecordInfoAppLayerData       recordInfo;
};
 