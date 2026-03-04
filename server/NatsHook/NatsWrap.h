#pragma once
#include <stdio.h>
#include <string.h>
#include <functional>
#include <memory>
#include <string>
#include "nats.h"
#include "nats.h"

#include "NatsTopic.h"
using namespace std;
#include "NatsHook.h"
extern "C"
{
#ifdef WIN32
#include "include\n-win.h"
#include "../../thirdpaty_win/Nats-C/nats/src/timer.h"
#else
#include "nats/include/src/include/n-unix.h"
#include "nats/include/src/timer.h"
#endif

 }
class CNatsWrap
{
public:
	CNatsWrap();
	~CNatsWrap();
 
	typedef std::function<void(const string &strRecvBody)> NatsRequesterResultFunc;

	static CNatsWrap *GetInstance();
	void SetNatsServerUrl(std::string);
	bool  Connect();
	bool PublishMessage(std::string sTopic, void *pData, int nLen);
	bool PublishMessage(std::string sTopic, char *pData);
	bool PublishRequestMessage(std::string sTopic, char *pData);
	bool PublishRequestMessage2(std::string sTopic, char *pData, const NatsRequesterResultFunc&onResult,int timeOutSecond);
public:
	void  RealRegNatsTimerCB();

protected:
	std::string m_sNatsUrl;
	natsConnection      *m_pConnect = NULL;

	natsOptions      *m_opts = NULL;
	natsTimer *m_pRegsTimer = nullptr;
};

