#pragma once
#include "PlayBackCommonDef.h"
#include <list>
#include "utilities.h"
class CPlayBackEntityBase;
class CPlayBackManger
{
public:
    static CPlayBackManger* Instance();
	E_PLAY_BACK_ERROR  RegistPlayBackEntity(CPlayBackEntityBase *pEntity);
	E_PLAY_BACK_ERROR  UnRegistPlayBackEntity(CPlayBackEntityBase *pEntity);
	CPlayBackEntityBase *GetPlayBackBySession(std::string sSession);
	CPlayBackEntityBase *GetPlayBackBySSRC(std::string sSSRC);

	E_PLAY_BACK_ERROR ExePlayBackCommand(_tagPlayBackCmdBase*);
	void OnTimer(int nTimerID);
private:
    CPlayBackManger();
    ~CPlayBackManger();
    
protected:
	Mutex     m_Mutex;
	std::list<CPlayBackEntityBase*>m_PlayBackEntityList;
};