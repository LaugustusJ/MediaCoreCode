#pragma once
#include "PlayBackCommonDef.h"
#include "PlayBackManger.h"
#include "PlayBackBase.h"

#include <stdint.h>
#include <string>
#include <event2/util.h>
#include <event2/event_struct.h>
#include <event2/listener.h>
#include <event2/event.h>
#include <event2/http.h>
#include <event2/buffer.h>
#include <event2/bufferevent.h>
#include <event2/keyvalq_struct.h>
#include <event2/http_struct.h>
#include <event2/event_compat.h>
#include <event2/http_compat.h>

#include "MediaZlk.h"
class CPlayBackApp;
class CHttpServer
{
public:
    CHttpServer* Instance();
    bool init(std::string& addr, int port);

public:
    CHttpServer(CPlayBackApp*pApp);
    ~CHttpServer();

 
public:
	static void VersionCb(struct evhttp_request* req, void* arg);
	static void DefaultDocumentCb(struct evhttp_request* req, void* arg);
	static void EvHttpConnCloseCb(struct evhttp_connection * httpEvconn, void* arg);
	static void OnTimeout(evutil_socket_t s, short int events, void *arg);
    
protected:
 
    static void _handlePlayback(struct evhttp_request *req,void *arg);
    static void _handlePlaybackCtrl(struct evhttp_request *req,void *arg);
    static void _handleDownload(struct evhttp_request *req,void *arg);
    static void _handleDownloadCtrl(struct evhttp_request *req,void *arg);

    struct evhttp *m_pServer;
	struct evhttp_bound_socket* handle_;
	CPlayBackApp *m_pMainApp = NULL;
	event_base *evBase_;
};