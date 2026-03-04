#pragma once
#include "application.h"
#include "event2/util.h"
#include "event2/event.h"
#include <atomic>
using namespace std;
class CHttpServer;
 


class CPlayBackApp :
	public Application {
public:
	CPlayBackApp();
	virtual ~CPlayBackApp();

	virtual bool Initialize();

 
private:
	static void OnLogTimer(evutil_socket_t s, short int events, void *arg);
	static void OnTimeout(evutil_socket_t s, short int events, void *arg);
 
	bool  StartServers();
 
	CHttpServer* pHttpServer_=NULL;
 
};
