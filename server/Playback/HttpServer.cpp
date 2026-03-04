#include "HttpServer.h"
#include "PlayBackApp.h"

extern std::atomic<int> msgEventId;

#define HTTP_TIMEOUT 10
#define BUF_MAX 1024*1024
#include "MediaZlk.h"

E_PLAY_BACK_ERROR static CheckHttpReqValid(struct evhttp_request *req)
{
	std::string cmdType;
	switch (evhttp_request_get_command(req)) {
	case EVHTTP_REQ_GET: cmdType = "GET"; break;
	case EVHTTP_REQ_POST: cmdType = "POST"; break;
	case EVHTTP_REQ_HEAD: cmdType = "HEAD"; break;
	case EVHTTP_REQ_PUT: cmdType = "PUT"; break;
	case EVHTTP_REQ_DELETE: cmdType = "DELETE"; break;
	case EVHTTP_REQ_OPTIONS: cmdType = "OPTIONS"; break;
	case EVHTTP_REQ_TRACE: cmdType = "TRACE"; break;
	case EVHTTP_REQ_CONNECT: cmdType = "CONNECT"; break;
	case EVHTTP_REQ_PATCH: cmdType = "PATCH"; break;
	default: cmdType = "unknown"; break;
	}

	if (cmdType != "POST")
	{
		ErrorL <<"Unsupported command type! type=" << cmdType;
		return E_PLAY_BACK_ERROR_INVALID_METHOD;
	}

	const char *uri = evhttp_request_get_uri(req);
	struct evhttp_uri *decoded = NULL;
	const char *path = NULL;
	const char *decodedPath = NULL;
	if (strlen(uri) > 512)
	{
		ErrorL <<"Request too long,uri=" << uri;
		return E_PLAY_BACK_ERROR_INVALID_REQ;
	}

	decoded = evhttp_uri_parse(uri);
	if (!decoded) {
		ErrorL <<"Sending BADREQUEST,uri=" << uri;
		return E_PLAY_BACK_ERROR_INVALID_REQ;
	}

	path = evhttp_uri_get_path(decoded);
	if (!path) path = "/";

	decodedPath = evhttp_uridecode(path, 0, NULL);
	if (decodedPath == NULL) {
		if (decoded)
			evhttp_uri_free(decoded);
		if (decodedPath)
			free((void*)decodedPath);
		return E_PLAY_BACK_ERROR_INVALID_REQ;
	}

	if (strstr(decodedPath, "..")) {
		if (decoded)
			evhttp_uri_free(decoded);
		if (decodedPath)
			free((void*)decodedPath);
		return E_PLAY_BACK_ERROR_INVALID_REQ;
	}
	if (decoded)
		evhttp_uri_free(decoded);
	if (decodedPath)
		free((void*)decodedPath);

	return E_PLAY_BACK_ERROR_OK;
}


void static GetPostMsg(char *buf, struct evhttp_request *req)
{
	size_t post_size = 0;
	
	post_size = evbuffer_get_length(req->input_buffer);//获取数据长度
	if (post_size <= 0)
	{
		ErrorL << "post msg is empty!";
	}
	else
	{
		size_t copy_len = post_size > BUF_MAX ? BUF_MAX : post_size;
		InfoL << "post data len:" << post_size << " copy len:" << copy_len;
		memcpy(buf, evbuffer_pullup(req->input_buffer,-1), copy_len);
		buf[copy_len] = '\0';
		InfoL << "post data:" << buf;
	}
}

std::string static GetErrorMsgByCode(E_PLAY_BACK_ERROR code)
{
	return GetOCErrorDescript(code);
}

int static GetErrorNumByCode(E_PLAY_BACK_ERROR code)
{
	//TODO
	return code;
}

void static DoResponse(struct evhttp_request *req, const std::string & data)
{
	//回响应
	struct evbuffer * retbuff = evbuffer_new();
	if(retbuff == NULL)
	{
		ErrorL << "create retbuff failed.";
		return;
	}
	evbuffer_add_printf(retbuff, data.c_str());
	evhttp_add_header(evhttp_request_get_output_headers(req), "Content-Type", "application/json;charset=UTF-8");
	evhttp_send_reply(req,HTTP_OK,"OK",retbuff);
	evbuffer_free(retbuff);
}

CHttpServer::CHttpServer(CPlayBackApp*pApp)
{
	m_pMainApp = pApp;

	if (pApp)
		evBase_ = pApp->GetEvBase();
	else
		evBase_ = event_base_new();
}

CHttpServer::~CHttpServer()
{
    if (m_pServer)
    {
	    evhttp_free(m_pServer);
        m_pServer = NULL;
    }
}

bool CHttpServer::init(std::string& addr, int port)
{	
	m_pServer = evhttp_new(evBase_);
	if(m_pServer == NULL)
	{
		ErrorL << "playback http server create failed.";
		return false;
	}
	

	//设置事件处理函数，evhttp_set_cb针对每一个事件(请求)注册一个处理函数，
	//区别于evhttp_set_gencb函数，是对所有请求设置一个统一的处理函数
	evhttp_set_cb(m_pServer,"/onecity/cc/vp/media/play_back",CHttpServer::_handlePlayback, this);
	evhttp_set_cb(m_pServer,"/onecity/cc/vp/media/play_back_ctrl",CHttpServer::_handlePlaybackCtrl, this);
	evhttp_set_cb(m_pServer,"/onecity/cc/vp/media/down_load",CHttpServer::_handleDownload, this);
	evhttp_set_cb(m_pServer,"/onecity/cc/vp/media/down_load_ctrl",CHttpServer::_handleDownloadCtrl, this);
	
	evhttp_set_gencb(m_pServer, CHttpServer::DefaultDocumentCb, this);
   	evhttp_set_timeout(m_pServer, HTTP_TIMEOUT);
	if (!addr.length())
		addr = "0.0.0.0";
 
	handle_ = evhttp_bind_socket_with_handle(m_pServer, addr.c_str(), port);
	if (!handle_) {
		//Write_Log(LOGERROR, "Couldn't bind to port %d. Exiting...", (int)port);
		evhttp_free(m_pServer);
		return false;
	} 

	//Write_Log(LOGINFO, "HTTPServer listening on %s:%d", ip, port);

	event* timerEvent = event_new(evBase_, msgEventId--, EV_TIMEOUT | EV_PERSIST, CHttpServer::OnTimeout, this);
	timeval tmVal;
	tmVal.tv_sec = 60;
	tmVal.tv_usec = 0;
	event_add(timerEvent, &tmVal);
	return true;
}
void CHttpServer::DefaultDocumentCb(struct evhttp_request *req, void *arg) {

	struct evhttp_connection *evHttpConn = evhttp_request_get_connection(req);
	evhttp_connection_set_timeout(evHttpConn, 5);

	const char* uri = evhttp_request_get_uri(req);

	evhttp_send_error(req, HTTP_NOTFOUND, NULL);

	//Write_Log(LOGWARNING, "Not found, uri=%s", uri);
}

void CHttpServer::VersionCb(struct evhttp_request *req, void *arg) {
	struct evhttp_connection *evHttpConn = evhttp_request_get_connection(req);
	evhttp_connection_set_closecb(evHttpConn, CHttpServer::EvHttpConnCloseCb, req);
	evhttp_connection_set_timeout(evHttpConn, 5);

	char data[BUFSIZ] = "Initial version, 2017-06-02<p>"
		"copy right @cmcc<p>";
	struct evbuffer *evbuf = evbuffer_new();
	evbuffer_add(evbuf, data, strlen(data));
	evhttp_send_reply(req, HTTP_OK, "OK", evbuf);
	evbuffer_free(evbuf);
}

void CHttpServer::EvHttpConnCloseCb(struct evhttp_connection *httpEvconn, void* arg) {
	struct bufferevent* bev = evhttp_connection_get_bufferevent(httpEvconn);
	evutil_socket_t fd = bufferevent_getfd(bev);
	struct sockaddr_storage ss;
	ev_socklen_t socklen = sizeof(ss);
	char addrbuf[128];
	void *inaddr = NULL;
	const char *addr = NULL;
	int port = -1;
	memset(&ss, 0, sizeof(ss));
	if (getpeername(fd, (struct sockaddr *)&ss, &socklen)) {
		//Write_Log(LOGINFO, "getsockname() failed!");
	}
	if (ss.ss_family == AF_INET) {
		port = ntohs(((struct sockaddr_in*)&ss)->sin_port);
		inaddr = &((struct sockaddr_in*)&ss)->sin_addr;
	}
	else {
		//Write_Log(LOGINFO, "Weird address family %d", ss.ss_family);
	}
	addr = evutil_inet_ntop(ss.ss_family, inaddr, addrbuf, sizeof(addrbuf));
	if (addr) {
		//Write_Log(LOGINFO, "EvHttpConnCloseCb, req=%p, peer=%s:%d", arg, addr, port);
	}
	else {
		//Write_Log(LOGINFO, "EvHttpConnCloseCb, req=%p, evutil_inet_ntop failed!", arg);
	}
}
std::string 	 OnPlayBack(std::string  sValue)
{
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;

	_tagPlayBackCmdBase *cmd = NULL; 
	cmd = new _tagPlayBackStart();
	if (!cmd)
	{
		code = E_PLAY_BACK_ERROR_UNKNWON;
		goto End;
	}

	code = cmd->InitializeFromValue(sValue);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;
	code = CPlayBackManger::Instance()->ExePlayBackCommand(cmd);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;


End:
	InfoL << "process result:" << code << " msg:" << GetErrorMsgByCode(code);

	//回响应
	_responsePlayback resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
	if (cmd)
	{
		resp.handle = cmd->m_urlStream;
		delete cmd;
		cmd = NULL;
	}
	return resp.toResult();
}
std::string 	 OnPlayBack_Ctrl(std::string  sValue)
{
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	_tagPlayBackCmdBase *cmd = NULL;
	cmd = GetPlayBackCtrlCmd(sValue);
	if (!cmd)
	{
		code = E_PLAY_BACK_ERROR_UNKNWON;
		goto End;
	}

	code = cmd->InitializeFromValue(sValue);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;

	code = CPlayBackManger::Instance()->ExePlayBackCommand(cmd);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;

End:
	InfoL << "process result:" << code << " msg:" << GetErrorMsgByCode(code);

	//回响应
	_responsePlaybackCtrl resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
	if (cmd)
	{
		resp.handle = cmd->m_urlStream;
		delete cmd;
		cmd = NULL;
	}
	return resp.toResult();
}
std::string 	 OnDownLoad(std::string  sValue)
{
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	_tagPlayBackCmdBase *cmd = NULL;
	cmd = new _tagDownloadStart;
	if (!cmd)
	{
		code = E_PLAY_BACK_ERROR_UNKNWON;
		goto End;
	}

	code = cmd->InitializeFromValue(sValue);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;

	code = CPlayBackManger::Instance()->ExePlayBackCommand(cmd);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;

End:
	InfoL << "process result:" << code << " msg:" << GetErrorMsgByCode(code);

	//回响应
	_responseDownload resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
	if (cmd)
	{
		resp.handle = cmd->m_urlStream;
		delete cmd;
		cmd = NULL;
	}
	return resp.toResult();
}
std::string 	 OnDownLoad_Ctrl(std::string  sValue)
{
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	_tagPlayBackCmdBase *cmd = NULL;
	cmd = GetDownloadCtrlCmd(sValue);
	if (!cmd)
	{
		code = E_PLAY_BACK_ERROR_UNKNWON;
		goto End;
	}

	code = cmd->InitializeFromValue(sValue);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;

	code = CPlayBackManger::Instance()->ExePlayBackCommand(cmd);
	if (code != E_PLAY_BACK_ERROR_OK)
		goto End;

End:
	InfoL << "process result:" << code << " msg:" << GetErrorMsgByCode(code);

	//回响应
	_responseDownloadCtrl resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
	if (cmd)
	{
		resp.handle = cmd->m_urlStream;
		delete cmd;
		cmd = NULL;
	}
	return resp.toResult();
}
void CHttpServer::_handlePlayback(struct evhttp_request *req,void *arg)
{
	if(req == NULL)
	{
		ErrorL << "input param req is null.";
		return;
	}
	InfoL << "receive playback request.";
	static char buf[BUF_MAX + 1] = {0};
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	code = CheckHttpReqValid(req);
	std::string sDealResult;
	if (code != E_PLAY_BACK_ERROR_OK)
	{
		_responsePlayback resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
		sDealResult = resp.toResult();
		goto End;
	}
	GetPostMsg(buf, req);//获取请求数据，一般是json格式的数据
	sDealResult = OnPlayBack(buf);
End:
	//回响应
	DoResponse(req,sDealResult);
}

void CHttpServer::_handlePlaybackCtrl(struct evhttp_request *req,void *arg)
{
	if(req == NULL)
	{
		ErrorL << "input param req is null.";
		return;
	}
	InfoL << "receive playbackctrl request.";
	static char buf[BUF_MAX + 1] = {0};
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	std::string sDealResult;
	code = CheckHttpReqValid(req);
	if (code != E_PLAY_BACK_ERROR_OK)
	{
		_responsePlayback resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
		sDealResult = resp.toResult();
		goto End;
	}

	GetPostMsg(buf, req);//获取请求数据，一般是json格式的数据
	sDealResult = OnPlayBack_Ctrl(buf);

End:
	DoResponse(req, sDealResult);
}

void CHttpServer::_handleDownload(struct evhttp_request *req,void *arg)
{
	if(req == NULL)
	{
		ErrorL << "input param req is null.";
		return;
	}
	InfoL << "receive download request.";
	static char buf[BUF_MAX + 1] = {0};
	std::string sDealResult;
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	code = CheckHttpReqValid(req);
	if (code != E_PLAY_BACK_ERROR_OK)
	{
		_responsePlayback resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
		sDealResult = resp.toResult();
		goto End;
	}

	GetPostMsg(buf, req);//获取请求数据，一般是json格式的数据
	sDealResult = OnDownLoad(buf);
End:
	//回响应
	DoResponse(req, sDealResult);
}

void CHttpServer::_handleDownloadCtrl(struct evhttp_request *req,void *arg)
{
	if(req == NULL)
	{
		ErrorL << "input param req is null.";
		return;
	}
	InfoL << "receive downloadctrl request.";
	static char buf[BUF_MAX + 1] = {0};
	std::string sDealResult;
	E_PLAY_BACK_ERROR code = E_PLAY_BACK_ERROR_UNKNWON;
	_tagPlayBackCmdBase *cmd = NULL;
	code = CheckHttpReqValid(req);
	if (code != E_PLAY_BACK_ERROR_OK)
	{
		_responsePlayback resp(GetErrorNumByCode(code), GetErrorMsgByCode(code));
		sDealResult = resp.toResult();
		goto End;
	}

	GetPostMsg(buf, req);//获取请求数据，一般是json格式的数据
	sDealResult = OnDownLoad_Ctrl(buf);

End:
	DoResponse(req, sDealResult);
}
void CHttpServer::OnTimeout(evutil_socket_t s, short int events, void *arg)
{
	CHttpServer* pThis = (CHttpServer*)arg;
}