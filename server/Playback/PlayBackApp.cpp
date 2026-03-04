
#include "PlayBackApp.h"
#include <time.h>
#include <string>

#include"HttpServer.h"
//#include "RedisWrap.h"
#include "PlayBackSYCloud.h"
std::atomic<int> msgEventId(-1);
namespace mediakit 
{
	namespace PlayBack
	{
#define HTTP_PLAY_BACK "play_back."
		const string kPort = HTTP_PLAY_BACK"port";
		const string kUseMediaKitStreamID = HTTP_PLAY_BACK"useMediaKitStreamID";
		const string kUseTcpToMediaKit = HTTP_PLAY_BACK"useTcpToMediaKit";
		const string kUseLocalHook = HTTP_PLAY_BACK"useLocalHook";
		const string kUseNatsHook = HTTP_PLAY_BACK"useNatsHook";

		const string  kSYCloudAccessKey = HTTP_PLAY_BACK"sycloudAccessKey";
     	const string  kSYCloudSecretKey = HTTP_PLAY_BACK"sycloudSecretKey";
     	const string  kSYCloudHostName = HTTP_PLAY_BACK"sycloudHostName";
 
		onceToken token1([]()
		{
			mINI::Instance()[PlayBack::kPort] = 10060;
			mINI::Instance()[PlayBack::kUseMediaKitStreamID] = 0;
			mINI::Instance()[PlayBack::kUseTcpToMediaKit] = 0;
			mINI::Instance()[PlayBack::kUseLocalHook] = 0;
			mINI::Instance()[PlayBack::kUseNatsHook] =0;
			mINI::Instance()[PlayBack::kSYCloudAccessKey] ="7SQ1L4UX5G1W80HXX1AP";
			mINI::Instance()[PlayBack::kSYCloudSecretKey] ="GfE2cp50cWOupfXQ0spKT8qQgO4SQWAta6MrUTqn";
			mINI::Instance()[PlayBack::kSYCloudHostName] ="eos-beijing-4.cmecloud.cn";
		}, nullptr);
	}//namespace Http
}
//#include "redisclient.h"
//extern RedisClient* g_pRedisClient_;
CPlayBackApp::CPlayBackApp()
{
	pHttpServer_ = NULL;

}

 CPlayBackApp::~CPlayBackApp()
{
	CPlayBackFfmpeg_SYCloud::UnInitApi();
}
 
bool CPlayBackApp::StartServers()
{
	std::string sIP = "";
	int nPort = mINI::Instance()[PlayBack::kPort];

	bool bRet = pHttpServer_->init(sIP, nPort);
	if (!bRet)
		return false;
	
	//CHttpServer::Start();
	
	return true;
}
bool CPlayBackApp::Initialize()
{
	CPlayBackFfmpeg_SYCloud::InitApi();
	bool bSuccess = Application::Initialize();
/*	if (g_pRedisClient_ == NULL)
		g_pRedisClient_ = GetRedisClient( GetEvBase());
#ifdef WIN32
	 bool bCon =  g_pRedisClient_->ConnectToRedis(mINI::Instance()[SvcRegConfig::kRedisIp].c_str(), atoi(mINI::Instance()[SvcRegConfig::kRedisPort].c_str()), mINI::Instance()[SvcRegConfig::kRedisPass]);
	if (!bCon)
	{
		InfoL << "cant con to redis IP Port pass" << mINI::Instance()[SvcRegConfig::kRedisIp].c_str() << " Port " << mINI::Instance()[SvcRegConfig::kRedisPort].c_str()
			<< " pass " << mINI::Instance()[SvcRegConfig::kRedisPass].c_str();
		return false;
	} 
#endif */
	if (bSuccess) 
	{
		 
		if(pHttpServer_==NULL)
			pHttpServer_ = new CHttpServer(this);
		struct event* timerEvent = event_new(evBase_, msgEventId--, EV_TIMEOUT | EV_PERSIST, CPlayBackApp::OnLogTimer, this);
		timeval tmVal;
		tmVal.tv_sec = 50;
		tmVal.tv_usec = 0;
		event_add(timerEvent, &tmVal);

		 
		 timerEvent = event_new(evBase_, msgEventId--, EV_TIMEOUT | EV_PERSIST, CPlayBackApp::OnTimeout, this);
		 
		tmVal.tv_sec = 30;
		tmVal.tv_usec = 0;
		event_add(timerEvent, &tmVal);
		return StartServers();
	} 
	else 
	{
		//Write_Log(LOGERROR, "Application::Initialize() failed!");
	}

	return bSuccess;
}
void CPlayBackApp::OnLogTimer(evutil_socket_t s, short int events, void *arg) {
	struct tm tm1;
	time_t time1 = time(NULL);
	tm1 = *localtime(&time1);

	if (tm1.tm_hour == 0 && tm1.tm_min == 0) {
		//ConfigLog();
	}
	
}

void CPlayBackApp::OnTimeout(evutil_socket_t s, short int events, void *arg) {
	CPlayBackApp* pThis = (CPlayBackApp*) arg;
/*	int nMakeMediaUrlUseRedis = 0;
	nMakeMediaUrlUseRedis = (int)mINI::Instance()[General::make_stream_url_use_redis];
	if(nMakeMediaUrlUseRedis)
	   GetRedisValue("TimerCheckGet"); */
	CPlayBackManger::Instance()->OnTimer(0);
}
#include <pthread.h>
static bool g_bStopPalcBack = false;
pthread_t g_pTHreadPlayBackHandle;
void *PlayBackThread(void *)
{
	CPlayBackApp *pApp = new CPlayBackApp();
	pApp->Initialize();
	pApp->Run();
	return NULL;
}
bool StartPlayBackServer(void *, int nSize)
{
	pthread_create(&g_pTHreadPlayBackHandle, NULL, PlayBackThread, NULL);
	return true;
}