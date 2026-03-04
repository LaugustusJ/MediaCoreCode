#include "NatsWrap.h"
#include "Util/File.h"
#include "Util/logger.h"
#include "Util/SSLBox.h"
#include "Util/onceToken.h"
#include "Util/CMD.h"
#ifdef WIN32
#pragma  comment(lib,"nats_staticd.lib")
#pragma  comment(lib,"nats_staticd.lib")
#pragma  comment(lib,"libssl32MDd.lib")
#pragma  comment(lib,"libcrypto32MDd.lib")
#pragma  comment(lib,"protobuf-c.lib")
#endif 
using namespace toolkit;
void RegNatsTimerCB(struct __natsTimer *timer, void* closure)
{
	CNatsWrap *pWrap = (CNatsWrap*)closure;
	return pWrap->RealRegNatsTimerCB();
}
void RegNatsTimerStopCB(struct __natsTimer *timer, void* closure)
{

}
static void
connectedCB(natsConnection *nc, void *closure)
{
	char url[256];

	natsConnection_GetConnectedUrl(nc, url, sizeof(url));
	printf("Connected to %s\n", url);
}

static void
reConnectedCB(natsConnection *nc, void *closure)
{
	char url[256];

	natsConnection_GetConnectedUrl(nc, url, sizeof(url));
	InfoL << "ReConnected to " << url;
}

static void
disConnectedCB(natsConnection *nc, void *closure)
{
	const char  *err = NULL;

	natsConnection_GetLastError(nc, &err);
	InfoL << "DisConnected! Error:" << err;
}

static void
closedCB(natsConnection *nc, void *closure)
{
	bool        *closed = (bool*)closure;
	const char  *err = NULL;

	natsConnection_GetLastError(nc, &err);
	printf("Connect failed: %s\n", err);
	*closed = true;
}
CNatsWrap::CNatsWrap()
{
	natsOptions_Create(&m_opts);
	natsTimer_Create(&m_pRegsTimer, RegNatsTimerCB, RegNatsTimerStopCB,60*1000*3, (void*)this);
 
}


CNatsWrap::~CNatsWrap()
{
	natsTimer_Stop(m_pRegsTimer);
}
 
void CNatsWrap::RealRegNatsTimerCB( )
{
	bool isClosed = natsConnection_IsClosed(m_pConnect);
	bool isReconnecting = natsConnection_IsReconnecting(m_pConnect);
	InfoL << "register nats! isclosed:" << isClosed << "; isreconnecting:" << isReconnecting;
	if (!isClosed && !isReconnecting)
	{
		std::string sRegValuie = GetNatsRegistJson().toStyledString();
		CNatsWrap::GetInstance()->PublishMessage(NATS_TOPIC_REGIST, (char*)sRegValuie.c_str());
	}
}
CNatsWrap *CNatsWrap::GetInstance()
{
	static CNatsWrap  s_natsWrap;
	return &s_natsWrap;
}
void CNatsWrap::SetNatsServerUrl(std::string sUrl)
{
	m_sNatsUrl = sUrl;
	char        *serverUrls[1];
	serverUrls[0] = (char*)sUrl.c_str();
	natsOptions_SetServers(m_opts, (const char**)serverUrls, 1);
}
bool  CNatsWrap::Connect()
{
	if (WIN_DEBUG_TRACE_SOURCE)
		return true;

	natsStatus s = natsOptions_SetRetryOnFailedConnect(m_opts, true, connectedCB, this);
	s = natsOptions_SetAllowReconnect(m_opts, true);
	s = natsOptions_SetReconnectJitter(m_opts, 2000, 3000);
	s = natsOptions_SetMaxReconnect(m_opts, 30 * 60 * 24);
	s = natsOptions_SetDisconnectedCB(m_opts, disConnectedCB, (void*)this);
	s = natsOptions_SetReconnectedCB(m_opts, reConnectedCB, (void*)this);
	s = natsOptions_SetClosedCB(m_opts, closedCB, (void*)this);

	s = natsConnection_Connect(&m_pConnect, m_opts);
	if (s == NATS_OK)
	{
		return true;
	}
	return false;
}
bool CNatsWrap::PublishMessage(std::string sTopic, void *pData, int nLen)
{
	//natsConnection_PublishString(m_pConnect,)
	return false;
}
bool CNatsWrap::PublishMessage(std::string sTopic, char *pData)
{
	if (WIN_DEBUG_TRACE_SOURCE)
		return true;
	natsStatus          s = natsConnection_PublishString(m_pConnect, sTopic.c_str(), pData );
	InfoL << "PublishMessage topic " << sTopic.c_str() << "Value " << pData << "ret " << s;

	return s == NATS_OK;
}
bool CNatsWrap::PublishRequestMessage(std::string sTopic, char *pData)
{
	if (WIN_DEBUG_TRACE_SOURCE)
		return true;
	natsMsg             *reply = NULL;
	natsStatus          s = natsConnection_RequestString(&reply,m_pConnect, sTopic.c_str(), pData,3000);
	if (s == NATS_OK)
	{
		int nLen = natsMsg_GetDataLength(reply);
		std::string sRecvValue = natsMsg_GetData(reply);
		// If we are here, we should have received the reply
		printf("Received reply: %.*s\n",
			natsMsg_GetDataLength(reply),
			natsMsg_GetData(reply));

		 
		natsMsg_Destroy(reply);
	}
	return s == NATS_OK;
}
bool CNatsWrap::PublishRequestMessage2(std::string sTopic, char *pData, const NatsRequesterResultFunc&onResult, int timeOutSecond)
{
	if (WIN_DEBUG_TRACE_SOURCE)
		return true;

	natsMsg             *reply = NULL;
	natsStatus          s = natsConnection_RequestString(&reply, m_pConnect, sTopic.c_str(), pData, timeOutSecond);
	std::string sRecvValue;
	if (s == NATS_OK)
	{
		int nLen = natsMsg_GetDataLength(reply);
		sRecvValue = natsMsg_GetData(reply);
		// If we are here, we should have received the reply
		printf("Received reply: %.*s\n",
			natsMsg_GetDataLength(reply),
			natsMsg_GetData(reply));
	

		natsMsg_Destroy(reply);
	}	
	else
	{
		//
		sRecvValue = "";
	}
	InfoL << "NatsRequest topic " << sTopic.c_str() << "	Value " << pData << "recv " << sRecvValue.c_str();
	onResult(sRecvValue);
	return s == NATS_OK;
}
