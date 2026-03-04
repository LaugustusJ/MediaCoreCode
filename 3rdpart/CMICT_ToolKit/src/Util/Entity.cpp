#include "Entity.h"
bool CEntityProperty::SetProperty(int nPID, void *pData, int nSize)
{
	switch (nPID)
	{
	case PID_IS_DYNAMIC_RTP_SERVER:
		if (nSize == sizeof(int)&&pData)
		{
			m_bIsDynamicPortServer = *(int *)pData;
		 }
		return true;
     case PID_IS_AUDIO_TALK_STREAM:
		if (nSize == sizeof(int)&&pData)
		{
			m_bIsOnlyAudioStream = *(int *)pData;
		 }
		return true;
	 case PID_AUDIO_TALK_PEER_STREAM:
	 {
		 if (pData)
			 m_sAudioTalkPeerStreamID = (char*)pData;
		 return true;
	 }
	default:
		return false;
	}
}
 bool CEntityProperty::GetProperty(int nPID, void *pData, int nSize)
{
	 switch (nPID)
	 {
	 case PID_IS_DYNAMIC_RTP_SERVER:
		 if (nSize == sizeof(int) && pData)
		 {
			 *(int *)pData = m_bIsDynamicPortServer;
		 }
		 return true;
	  case PID_IS_AUDIO_TALK_STREAM:
		 if (nSize == sizeof(int) && pData)
		 {
			 *(int *)pData = m_bIsOnlyAudioStream;
		 }
		 return true;
	  case PID_AUDIO_TALK_PEER_STREAM:
	  {
		  if (pData)
		  {
			  ::memset(pData, 0, nSize);
			  ::memcpy(pData, m_sAudioTalkPeerStreamID.c_str(), m_sAudioTalkPeerStreamID.length());
		  }

		  return true;
	  }
	 default:
		 return false;
	 }
}

bool CEntityProperty::GetPropertySize(int nPID, int * pSize)
{
	bool bRet = true;
	switch (nPID)
	{
	case PID_RECV_MEDIA_TIMEOUT:
	{
		if (pSize)
			*pSize = sizeof(int);
	}
	break;
	case PID_RTP_PROCESS_ENTITY:
	{
		if (pSize)
			*pSize = sizeof(void*);
	}
	break;
	case PID_IS_AUDIO_TALK_STREAM:
	{
		if (pSize)
			*pSize = sizeof(int);
	}
	break;
	case PID_IS_DYNAMIC_RTP_SERVER:
	{
		if (pSize)
			*pSize = sizeof(int);
	}
	break;
	default:
		bRet = false;
		break;
	}
	return bRet;
}