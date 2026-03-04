#include "PlayBackManger.h"
#include "PlayBackBase.h"
CPlayBackManger::CPlayBackManger()
{

}

CPlayBackManger::~CPlayBackManger()
{

}

CPlayBackManger* CPlayBackManger::Instance()
{
    static CPlayBackManger manager;
    return &manager;
}
 
E_PLAY_BACK_ERROR CPlayBackManger::ExePlayBackCommand(_tagPlayBackCmdBase*pCmd)
{
	if (!pCmd)
		return E_PLAY_BACK_ERROR_INVALID_PARAM;
	E_PLAY_BACK_CMD_TYPE eCmd = pCmd->GetCommandType();
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_UNKNWON;
	switch (eCmd)
	{
	case E_PLAY_BACK_CMD_START:
	case E_DOWN_LOAD_CMD_START:

	{
		_tagPlayBackStart *pPlayBackCmd = (_tagPlayBackStart*)pCmd;
		std::string sSSRC = pCmd->m_ssrc;
		{
			CPlayBackEntityBase *pEntityOld = GetPlayBackBySSRC(pCmd->m_ssrc);
			if (pEntityOld)
				return E_PLAY_BACK_ERROR_RESOURCE_ALREADY_EXCIST;
		}
		CPlayBackEntityBase *pEntity = CPlayBackEntityBase::CreatePlayBackEntityByType((E_STORAGE_SPACE_TYPE)pPlayBackCmd->m_storageType);
		if (pEntity)
		{
			pEntity->SetBaseInfo( *pPlayBackCmd);
			eRet = pEntity->ExePlayBackCommand(pCmd);
			if (eRet != E_PLAY_BACK_ERROR_OK)
			{
				delete pEntity;
				UnRegistPlayBackEntity(pEntity);
			}
		}
	}
	 break;
	case 	E_PLAY_BACK_CMD_SPEED_CTRL:
	case 	E_PLAY_BACK_CMD_DRAG_CTRL:
	case 	E_PLAY_BACK_CMD_PAUSE:
	case 	E_PLAY_BACK_CMD_RESUME:
	case 	E_PLAY_BACK_CMD_STOP:
	case E_DOWN_LOAD_CMD_SPEED_CTRL:
	{
		_tagPlayBackStart *pPlayBackCmd = (_tagPlayBackStart*)pCmd;
		CPlayBackEntityBase *pEntity = GetPlayBackBySession(pCmd->m_urlStream);
		if (pEntity)
		{
			return	pEntity->ExePlayBackCommand(pCmd);
		}
		else
			return E_PLAY_BACK_ERROR_RESOURCE_NO_EXCIST;
	}
	break;
	default:
		return E_PLAY_BACK_ERROR_NOTIMPL;
	}
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackManger::RegistPlayBackEntity(CPlayBackEntityBase *pEntity)
{
	bool bHas = false;
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_UNKNWON;
	MutexProxy lck(m_Mutex);
	for (CPlayBackEntityBase *pDev : m_PlayBackEntityList)
	{
		if (pDev == pEntity)
		{
			eRet = E_PLAY_BACK_ERROR_RESOURCE_ALREADY_EXCIST;
			bHas = true;
			break;
		}
	}
	if (!bHas)
	{
		m_PlayBackEntityList.push_back(pEntity);
		eRet = E_PLAY_BACK_ERROR_OK;
	}
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackManger::UnRegistPlayBackEntity(CPlayBackEntityBase *pEntity)
{
	bool bHas = false;
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_RESOURCE_NO_EXCIST;
	MutexProxy lck(m_Mutex);
	for (CPlayBackEntityBase *pDev : m_PlayBackEntityList)
	{
		if (pDev == pEntity)
		{
			eRet = E_PLAY_BACK_ERROR_RESOURCE_ALREADY_EXCIST;
			bHas = true;
			break;
		}
	}
	if (bHas)
	{
		m_PlayBackEntityList.remove(pEntity);
		eRet = E_PLAY_BACK_ERROR_OK;
	}
	return eRet;
}
CPlayBackEntityBase *CPlayBackManger::GetPlayBackBySession(std::string sSession)
{
	CPlayBackEntityBase *pFind = nullptr;
	MutexProxy lck(m_Mutex);
	for (CPlayBackEntityBase *pEntity : m_PlayBackEntityList)
	{
		if (pEntity->GetPlayBackSessionID() == sSession&&pEntity->GetPlayState() != E_PLAY_BACK_STATE_OVER)
		{
			pFind = pEntity;
			break;
		}
	}
	 
	return pFind;
}
CPlayBackEntityBase *CPlayBackManger::GetPlayBackBySSRC(std::string sSSRC)
{
	CPlayBackEntityBase *pFind = nullptr;
	MutexProxy lck(m_Mutex);
	for (CPlayBackEntityBase *pEntity : m_PlayBackEntityList)
	{
		std::string sSSROld = pEntity->GetPlayBackSSRC();
		if (sSSROld.compare(sSSRC) == 0 && pEntity->GetPlayState() != E_PLAY_BACK_STATE_OVER)
		{
			pFind = pEntity;
			break;
		}
	}

	return pFind;
}
void CPlayBackManger::OnTimer(int nTimerID)
{
	MutexProxy lck(m_Mutex);
	list<CPlayBackEntityBase*>::iterator iterBegin = m_PlayBackEntityList.begin();
	list<CPlayBackEntityBase*>::iterator iterEnd = m_PlayBackEntityList.end();
	for (; iterBegin!=iterEnd;)
	{
		CPlayBackEntityBase *pEntity = *iterBegin;
		bool bAdd = true;
		if (pEntity->GetPlayState() == E_PLAY_BACK_STATE_OVER)
		{	
			timeval  timeNow;
			gettimeofday(&timeNow, NULL);
			if (timeNow.tv_sec - pEntity->GetPlayOverTime() >= 10 && pEntity->GetPlayOverTime())
			{
				iterBegin = m_PlayBackEntityList.erase(iterBegin);
				bAdd = false;
				delete pEntity;
				
			}
		
		}
		if (bAdd)
			iterBegin++;
	}
}