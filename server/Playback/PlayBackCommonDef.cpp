#include "PlayBackCommonDef.h"
#include "Util/logger.h""
using namespace toolkit;
_tagPlayBackCmdBase::_tagPlayBackCmdBase()
{

}
bool _tagPlayBackCmdBase::IsValideJsonData(std::string sData)
{
    if (sData.empty())
		return false;
	Json::Reader jsonParser;
    Json::Value root;
    bool ret=false;
    try
    {
       ret = jsonParser.parse(sData, root);
    }
    catch(const std::exception& e)
    {
        ErrorL << "invalid json data";
        return false;
    }
    
	return ret;
}

E_PLAY_BACK_ERROR _tagPlayBackCmdBase::InitializeFromValue(std::string sData)
{
    if (!IsValideJsonData(sData))
    {
        return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    return E_PLAY_BACK_ERROR_OK;
}


_tagPlayBackStart::_tagPlayBackStart()
{
	SetCommandType(E_PLAY_BACK_CMD_START);
    SetPlayType(E_PLAY_TYPE_PLAY_BACK);
}
E_PLAY_BACK_ERROR _tagPlayBackStart::InitializeFromValue(std::string sData)
{
    if (!IsValideJsonData(sData))
    {
        return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
	  if (bRet)
	  {
		  m_mediaUrl = root.get("media_url", "").asString();
		  m_storageType = root.get("storage_type", -1).asInt();
		  m_ssrc = root.get("invite_stream", "").asString();
		  m_startTime = root.get("start_time", "").asString();
		  m_endTime = root.get("end_time", "").asString();
          m_urlStream = root.get("url_stream", "").asString();
	  }
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}

_tagPlayBackStopCtrl::_tagPlayBackStopCtrl()
{
	SetCommandType(E_PLAY_BACK_CMD_STOP);
    SetPlayType(E_PLAY_TYPE_PLAY_BACK);
}
E_PLAY_BACK_ERROR _tagPlayBackStopCtrl::InitializeFromValue(std::string sData)
{
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
		if (bRet)
		{
            m_urlStream = root.get("ctrl_handle", "").asString();
		}
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}


_tagPlayBackResumeCtrl::_tagPlayBackResumeCtrl()
{
	SetCommandType(E_PLAY_BACK_CMD_RESUME);
    SetPlayType(E_PLAY_TYPE_PLAY_BACK);
}
E_PLAY_BACK_ERROR _tagPlayBackResumeCtrl::InitializeFromValue(std::string sData)
{
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
		if (bRet)
		{
            m_urlStream = root.get("ctrl_handle", "").asString();
		}
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}


_tagPlayBackPauseCtrl::_tagPlayBackPauseCtrl()
{
	SetCommandType(E_PLAY_BACK_CMD_PAUSE);
    SetPlayType(E_PLAY_TYPE_PLAY_BACK);
}
E_PLAY_BACK_ERROR _tagPlayBackPauseCtrl::InitializeFromValue(std::string sData)
{
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
		if (bRet)
		{
            m_urlStream = root.get("ctrl_handle", "").asString();
		}
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}


_tagPlayBackSpeedCtrl::_tagPlayBackSpeedCtrl()
{
	SetCommandType(E_PLAY_BACK_CMD_SPEED_CTRL);
    SetPlayType(E_PLAY_TYPE_PLAY_BACK);
}
E_PLAY_BACK_ERROR _tagPlayBackSpeedCtrl::InitializeFromValue(std::string sData)
{
    if (!IsValideJsonData(sData))
    {
        return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
		if (bRet)
		{
            m_urlStream = root.get("ctrl_handle", "").asString();
			nSpeed = root.get("value", -1).asInt();
		}
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}


_tagPlayBackDragCtrl::_tagPlayBackDragCtrl()
{
	SetCommandType(E_PLAY_BACK_CMD_DRAG_CTRL);
    SetPlayType(E_PLAY_TYPE_PLAY_BACK);
}
E_PLAY_BACK_ERROR _tagPlayBackDragCtrl::InitializeFromValue(std::string sData)
{
    if (!IsValideJsonData(sData))
    {
        return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
		if (bRet)
		{
            m_urlStream = root.get("ctrl_handle", "").asString();
			nSecOffSet = root.get("value", -1).asInt();
		}
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}

_tagDownloadStart::_tagDownloadStart()
{
	SetCommandType(E_DOWN_LOAD_CMD_START);
    SetPlayType(E_PLAY_TYPE_DOWNLOAD);
}
E_PLAY_BACK_ERROR _tagDownloadStart::InitializeFromValue(std::string sData)
{
	m_ePlayType = E_PLAY_TYPE_DOWNLOAD;

    if (!IsValideJsonData(sData))
    {
        return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    Json::Reader jsonParser;
    Json::Value root;
    try
    {
		E_PLAY_BACK_ERROR eRet = 	_tagPlayBackStart::InitializeFromValue(sData);
		if (eRet != E_PLAY_BACK_ERROR_OK)
			return eRet;
		bool bRet = false;
		bRet = jsonParser.parse(sData, root);
		if (bRet)
		{
			m_nSpeed = root.get("speed", 1).asInt();
		}
    }
    catch(const std::exception& e)
    {
       return E_PLAY_BACK_ERROR_INVALID_JSONDATA;
    }
    
    return E_PLAY_BACK_ERROR_OK;
}
_tagDownloadSpeedCtrl::_tagDownloadSpeedCtrl(){
    SetCommandType(E_DOWN_LOAD_CMD_SPEED_CTRL);
    SetPlayType(E_PLAY_TYPE_DOWNLOAD);
}
_tagDownloadDragCtrl::_tagDownloadDragCtrl(){
    SetCommandType(E_DOWN_LOAD_CMD_DRAG_CTRL);
    SetPlayType(E_PLAY_TYPE_DOWNLOAD);
}
_tagDownloadPauseCtrl::_tagDownloadPauseCtrl(){
    SetCommandType(E_DOWN_LOAD_CMD_PAUSE);
    SetPlayType(E_PLAY_TYPE_DOWNLOAD);
}
_tagDownloadResumeCtrl::_tagDownloadResumeCtrl(){
    SetCommandType(E_DOWN_LOAD_CMD_RESUME);
    SetPlayType(E_PLAY_TYPE_DOWNLOAD);
}
_tagDownloadStopCtrl::_tagDownloadStopCtrl(){
    SetCommandType(E_DOWN_LOAD_CMD_STOP);
    SetPlayType(E_PLAY_TYPE_DOWNLOAD);
}


_tagPlayBackCmdBase * GetPlayBackCtrlCmd(const std::string & data)
{
	if (data.empty())
		return NULL;

	Json::Reader jsonParser;
    Json::Value root;
	_tagPlayBackCmdBase * cmd = NULL;
    try
    {
       jsonParser.parse(data, root);
	   int type = root.get("play_control", -1).asInt();
	   switch(type)
	   {
		   case 0 : 
		   {
			   cmd = new _tagPlayBackStopCtrl;
			   break;
		   }
		   case 1 :
			   cmd = new _tagPlayBackResumeCtrl;
			   break;
		   case 2 :
			   cmd = new _tagPlayBackPauseCtrl;
			   break;
		   case 3 :
		   {
			   cmd = new _tagPlayBackSpeedCtrl;
			   break;
		   }
		   case 4 :
		   {
			   cmd = new _tagPlayBackDragCtrl;
			   break;
		   }
		   default:
			   break;
	   }
    }
    catch(const std::exception& e)
    {
        ErrorL << "invalid json data";
        return NULL;
    }
	return cmd;
	
}


_tagPlayBackCmdBase * GetDownloadCtrlCmd(const std::string & data)
{
	if (data.empty())
		return NULL;

	Json::Reader jsonParser;
    Json::Value root;
	_tagPlayBackCmdBase * cmd = NULL;
    try
    {
       jsonParser.parse(data, root);
	   int type = root.get("down_load_control", -1).asInt();
	   switch(type)
	   {
		   case 0 : 
		   {
			   cmd = new _tagDownloadStopCtrl;
			   break;
		   }
		   case 1 :
			   cmd = new _tagDownloadResumeCtrl;
			   break;
		   case 2 :
			   cmd = new _tagDownloadPauseCtrl;
			   break;
		   case 3 :
		   {
			   cmd = new _tagDownloadSpeedCtrl;
			   break;
		   }
		   case 4 :
		   {
			   cmd = new _tagDownloadDragCtrl;
			   break;
		   }
		   default:
			   break;
	   }

    }
    catch(const std::exception& e)
    {
        ErrorL << "invalid json data";
        return NULL;
    }
	return cmd;
	
}