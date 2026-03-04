#ifndef PLAY_BACK_COMMON_DEF_H
#define PLAY_BACK_COMMON_DEF_H
#include <thread>
#include <mutex>
#include <condition_variable>
#include <list>
#include <map>
using namespace std;
#include "PlayBackErrorDef.h"
#include "MediaTypeCommonDef.h"
#include "../../3rdpart/jsoncpp/json.h"
struct _tagVMediaBaseInfo
{
	E_MEDIA_FARME_SUB_TYPE m_eVSubType;
	int m_nFrameRate = 25;
	int m_nWidth;
	int m_nHeight;
};
typedef _tagVMediaBaseInfo   V_MEDIA_BASEINFO;
typedef _tagVMediaBaseInfo   *PV_MEDIA_BASEINFO;

struct _tagAMediaBaseInfo
{
	E_MEDIA_FARME_SUB_TYPE m_eASubType;
	int m_nSample = 8000; 
	int m_nChannel;
	int m_nSampleBit = 16;
};
typedef _tagAMediaBaseInfo   A_MEDIA_BASEINFO;
typedef _tagAMediaBaseInfo   *PA_MEDIA_BASEINFO;

enum E_PLAY_BACK_STATE
{
	E_PLAY_BACK_STATE_UNSTART = 0,
	E_PLAY_BACK_STATE_PLAYING,/**/
	E_PLAY_BACK_STATE_PAUSEING,/**/
	E_PLAY_BACK_STATE_OVER,/**/

};

enum E_PLAY_BACK_CMD_TYPE
{
	E_PLAY_BACK_CMD_TYPE_INVALIDE = 0,


	E_PLAY_BACK_CMD_START,
	E_PLAY_BACK_CMD_SPEED_CTRL,
	E_PLAY_BACK_CMD_DRAG_CTRL,
	E_PLAY_BACK_CMD_PAUSE,
	E_PLAY_BACK_CMD_RESUME,
	E_PLAY_BACK_CMD_STOP,

	E_DOWN_LOAD_CMD_START=10,
	E_DOWN_LOAD_CMD_SPEED_CTRL,
	E_DOWN_LOAD_CMD_DRAG_CTRL,
	E_DOWN_LOAD_CMD_PAUSE,
	E_DOWN_LOAD_CMD_RESUME,
	E_DOWN_LOAD_CMD_STOP,

 

};
enum E_PLAY_TYPE
{
	E_PLAY_TYPE_UNKNOWN = 0,
	E_PLAY_TYPE_PLAY_BACK = 1,
	E_PLAY_TYPE_DOWNLOAD = 2,

};
struct _responseBase
{
	int code;
	std::string errMsg;
	_responseBase(){
		code = -1;
		errMsg = "UnKnown";
	};
	_responseBase(int c, const std::string & err){
		code = c;
		errMsg = err;
	};
	virtual Json::Value genHead(){
		Json::Value json;
		return json;
	};
	virtual Json::Value genBody(){
		Json::Value json;
		json["err_msg"] = errMsg;
		return json;
	};
	virtual std::string toResult(){
		Json::Value json;
		json["head"] = genHead();
		json["code"] = code;
		json["body"] = genBody();
		return json.toStyledString();
	};
};
struct _responsePlayback : public _responseBase
{
	std::string handle;
	_responsePlayback(int c, const std::string & err):_responseBase(c, err){};

	Json::Value genBody(){
		Json::Value json;
		json["err_msg"] = errMsg;
		json["ctrl_handle"] = handle;
		return json;
	};

};

struct _responseDownload : public _responseBase
{
	std::string handle;
	_responseDownload(int c, const std::string & err):_responseBase(c, err){};
	Json::Value genBody(){
		Json::Value json;
		json["err_msg"] = errMsg;
		json["ctrl_handle"] = handle;
		return json;
	};

};

struct _responsePlaybackCtrl : public _responseBase
{
	std::string handle;
	_responsePlaybackCtrl(int c, const std::string & err):_responseBase(c, err){};
	Json::Value genBody(){
		Json::Value json;
		json["err_msg"] = errMsg;
		json["ctrl_handle"] = handle;
		return json;
	};
};

struct _responseDownloadCtrl : public _responseBase
{
	std::string handle;
	_responseDownloadCtrl(int c, const std::string & err):_responseBase(c, err){};
	Json::Value genBody(){
		Json::Value json;
		json["err_msg"] = errMsg;
		json["ctrl_handle"] = handle;
		return json;
	};
};


#define IMP_PLAY_BACK_CMD_TYPE(type )\
  SetCommandType(x)\
{\
	  m_ePlayCmdType=x;\
}
struct _tagPlayBackCmdBase
{
	_tagPlayBackCmdBase();
	virtual E_PLAY_BACK_CMD_TYPE GetCommandType() { return m_ePlayCmdType; };
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
	virtual ~_tagPlayBackCmdBase(){};
	bool IsValideJsonData(std::string sData);
	std::string m_ssrc;
	std::string m_urlStream;
	E_PLAY_TYPE  m_ePlayType = E_PLAY_TYPE_UNKNOWN;
	E_PLAY_BACK_CMD_TYPE m_ePlayCmdType = E_PLAY_BACK_CMD_TYPE_INVALIDE;
	void SetCommandType(E_PLAY_BACK_CMD_TYPE type) { m_ePlayCmdType = type; }
	void SetPlayType(E_PLAY_TYPE type){ m_ePlayType = type;}
}; 

struct _tagPlayBackStart :public _tagPlayBackCmdBase
{
	_tagPlayBackStart();
	std::string m_mediaUrl;
	int m_storageType;
	std::string m_startTime;
	std::string m_endTime;
	int  m_nSpeed = 0;
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
};
struct _tagPlayBackSpeedCtrl :public _tagPlayBackCmdBase
{
	_tagPlayBackSpeedCtrl();
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
	int nSpeed;
};
struct _tagPlayBackDragCtrl :public _tagPlayBackCmdBase
{
	_tagPlayBackDragCtrl();
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
	int nSecOffSet = 0;
};
struct _tagPlayBackPauseCtrl :public _tagPlayBackCmdBase
{
	_tagPlayBackPauseCtrl();
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
};
struct _tagPlayBackResumeCtrl :public _tagPlayBackCmdBase
{
	_tagPlayBackResumeCtrl();
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
};
struct _tagPlayBackStopCtrl :public _tagPlayBackCmdBase
{
	_tagPlayBackStopCtrl();
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
};

struct _tagDownloadStart :public _tagPlayBackStart
{
	_tagDownloadStart();
 
	virtual E_PLAY_BACK_ERROR   InitializeFromValue(std::string); 
};

struct _tagDownloadSpeedCtrl :public _tagPlayBackSpeedCtrl
{
	_tagDownloadSpeedCtrl();
};
struct _tagDownloadDragCtrl :public _tagPlayBackDragCtrl
{
	_tagDownloadDragCtrl();
};
struct _tagDownloadPauseCtrl :public _tagPlayBackPauseCtrl
{
	_tagDownloadPauseCtrl();
};
struct _tagDownloadResumeCtrl :public _tagPlayBackResumeCtrl
{
	_tagDownloadResumeCtrl();
};
struct _tagDownloadStopCtrl :public _tagPlayBackStopCtrl
{
	_tagDownloadStopCtrl();
};

_tagPlayBackCmdBase * GetPlayBackCtrlCmd(const std::string & data);
_tagPlayBackCmdBase * GetDownloadCtrlCmd(const std::string & data);
#endif