#pragma once
#define PID_RTP_PROCESS_ENTITY    10000
#define PID_RECV_MEDIA_TIMEOUT    10001
#define PID_IS_AUDIO_TALK_STREAM  10002
#define PID_IS_DYNAMIC_RTP_SERVER  10003
#define PID_AUDIO_TALK_PEER_STREAM  10004
#ifndef _WINDOWS
#include<memory.h>
#include<stdio.h>
#endif
#include<iostream>
#include<string>
using namespace std;
class CEntityProperty
{
public:
	CEntityProperty() {};
	virtual ~CEntityProperty() {}
public:
	virtual bool SetProperty(int nPID, void *pData, int nSize);
	virtual bool GetProperty(int nPID, void *pData, int nSize);
	virtual bool GetPropertySize(int nPID, int *  nSize);
public:
	int m_bIsDynamicPortServer = false;
	int m_bIsOnlyAudioStream = false;
	std::string m_sAudioTalkPeerStreamID;
};