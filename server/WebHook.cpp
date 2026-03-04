/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include <sstream>
#include "Util/logger.h"
#include "Util/onceToken.h"
#include "Util/NoticeCenter.h"
#include "Common/config.h"
#include "Common/MediaSource.h"
#include "Http/HttpRequester.h"
#include "Network/TcpSession.h"
#include "Rtsp/RtspSession.h"
#include "Http/HttpSession.h"
#include "WebHook.h"
#include "WebApi.h"
#include "NatsHook/NatsHook.h"
#include "Rtp/RtpSelector.h"
#include "EventTrack.h"
#include "Http/HttpClientSendBinary.h"
#include "Playback/PlayBackErrorDef.h"
#include "FTPClient.h"
#include "pthread.h"
#include "SendFileToFileServerMgr.h"
#include "Common/config.h"

using namespace std;
using namespace Json;
using namespace toolkit;
using namespace mediakit;

/*
设备回复的SSRC 有效期 默认 最大 `0秒 如果超过 `10秒没有被应用 则删除
*/
#define SSRC_RESPONSE_EXPIRE_SECONDE   10
#define  HEART_BEAT_EXPIRE_SECONDE   60
static std::string sMediaServerID;
struct _tagUniqStreamInfo;
std::map<std::string /*SSRC_Invite */, _tagSipInviteInfo*>g_SipInviteInfoMap;
std::recursive_mutex  g_SipInviteInfoMapMutex;

std::map<std::string  /*sStreamID*/, long long >s_NotFoundHookedTime;
std::recursive_mutex  g_NotFoundHookedTimeMutex;


namespace Hook {
#define HOOK_FIELD "hook."

	const string kEnable = HOOK_FIELD"enable";
	const string kTimeoutSec = HOOK_FIELD"timeoutSec";
	const string kReadRedisSvrIPPortTimeoutSec = HOOK_FIELD"readRedisSvrIPPortTimeoutSec";
	const string kOnPublish = HOOK_FIELD"on_publish";
	const string kOnPlay = HOOK_FIELD"on_play";
	const string kOnFlowReport = HOOK_FIELD"on_flow_report";
	const string kOnRtspRealm = HOOK_FIELD"on_rtsp_realm";
	const string kOnRtspAuth = HOOK_FIELD"on_rtsp_auth";
	const string kOnStreamChanged = HOOK_FIELD"on_stream_changed";
	const string kOnStreamNotFound = HOOK_FIELD"on_stream_not_found";
	const string kOnRecordMp4 = HOOK_FIELD"on_record_mp4";
	const string kOnRecordTs = HOOK_FIELD"on_record_ts";
	const string kOnShellLogin = HOOK_FIELD"on_shell_login";
	const string kOnStreamNoneReader = HOOK_FIELD"on_stream_none_reader";
	const string kOnHttpAccess = HOOK_FIELD"on_http_access";
	const string kOnServerStarted = HOOK_FIELD"on_server_started";
	const string kOnServerKeepalive = HOOK_FIELD"on_server_keepalive";
	const string kAdminParams = HOOK_FIELD"admin_params";
	const string kAliveInterval = HOOK_FIELD"alive_interval";
	const string kRetry = HOOK_FIELD"retry";
	const string kRetryDelay = HOOK_FIELD"retry_delay";
	const string kPlayBackFileOver = HOOK_FIELD"on_play_back_file_over";;
	const string kDownLoadFileOver = HOOK_FIELD"on_down_load_file_over";
	const string kRtpSendError = HOOK_FIELD"on_rtp_send_error";
	const string kOnScreenShotResult = HOOK_FIELD"on_screenshot_result";
	const string kOnRecordResult = HOOK_FIELD"on_record_result";
	const string kOnFileServer = HOOK_FIELD"on_file_server";
	const string kOnTransVideoCode = HOOK_FIELD"on_trans_videocode";
	const string kOnStreamInfoReport = HOOK_FIELD"on_streaminfo_report";

	onceToken token([]() {
		mINI::Instance()[kEnable] = false;
		mINI::Instance()[kTimeoutSec] = 10;
		mINI::Instance()[kReadRedisSvrIPPortTimeoutSec] = 300;
		//默认hook地址设置为空，采用默认行为(例如不鉴权)
		mINI::Instance()[kOnPublish] = "";
		mINI::Instance()[kOnPlay] = "";
		mINI::Instance()[kOnFlowReport] = "";
		mINI::Instance()[kOnRtspRealm] = "";
		mINI::Instance()[kOnRtspAuth] = "";
		mINI::Instance()[kOnStreamChanged] = "";
		mINI::Instance()[kOnStreamNotFound] = "";
		mINI::Instance()[kOnRecordMp4] = "";
		mINI::Instance()[kOnRecordTs] = "";
		mINI::Instance()[kOnShellLogin] = "";
		mINI::Instance()[kOnStreamNoneReader] = "";
		mINI::Instance()[kOnHttpAccess] = "";
		mINI::Instance()[kOnServerStarted] = "";
		mINI::Instance()[kOnServerKeepalive] = "";
		//mINI::Instance()[kAdminParams] = "secret=035c73f7-bb6b-4889-a715-d9eb2d1925cc";
		mINI::Instance()[kAdminParams] = "secret=ef7b43fb-f4ad-66e9-435d-910eb92dedb6";
		mINI::Instance()[kAliveInterval] = 30.0;
		mINI::Instance()[kPlayBackFileOver] = "";
		mINI::Instance()[kDownLoadFileOver] = "";
		mINI::Instance()[kRtpSendError] = "";
		mINI::Instance()[kOnRecordResult] = "";
		mINI::Instance()[kOnFileServer] = "";
		mINI::Instance()[kOnTransVideoCode] = "";
		mINI::Instance()[kOnStreamInfoReport] = "";

		mINI::Instance()[kRetry] = 1;
		mINI::Instance()[kRetryDelay] = 3.0;
	}, nullptr);
}//namespace Hook

namespace Cluster {
#define CLUSTER_FIELD "cluster."
	const string kOriginUrl = CLUSTER_FIELD "origin_url";
	const string kTimeoutSec = CLUSTER_FIELD "timeout_sec";
	const string kRetryCount = CLUSTER_FIELD "retry_count";

	static onceToken token([]() {
		mINI::Instance()[kOriginUrl] = "";
		mINI::Instance()[kTimeoutSec] = 15;
		mINI::Instance()[kRetryCount] = 3;
	});

}//namespace Cluster
void RemoveInvalidSipInviteInfo(std::string sStreamID);
_tagSipInviteInfo ConsumeSipInviteInfoByRtpSSRC(std::string sSSRC, bool bRemove)
{

	_tagSipInviteInfo Info;
	lock_guard<recursive_mutex> lck(g_SipInviteInfoMapMutex);
	std::map<std::string /*SSRC */, _tagSipInviteInfo*>::iterator iterBegin = g_SipInviteInfoMap.begin();
	std::map<std::string /*SSRC */, _tagSipInviteInfo*>::iterator iterEnd = g_SipInviteInfoMap.end();
	for (; iterBegin != iterEnd; iterBegin++)
	{
		_tagSipInviteInfo* pTemp = iterBegin->second;

		if (pTemp && pTemp->sSSRCACK_Hex == sSSRC && !pTemp->m_bUsed)
		{
			long long timeNow = time(NULL);
			long lDiff = timeNow - pTemp->llLastUpdateTime;
			if (lDiff >= 0 && lDiff < SSRC_RESPONSE_EXPIRE_SECONDE)
			{
				Info = *pTemp;

				InfoL << " find stream  " << pTemp->sApiHookStreamID << "  by ssrc " << sSSRC;
				if (bRemove)
				{
					RemoveInvalidSipInviteInfo(Info.sApiHookStreamID);
				}
				break;
			}
			else
			{
				InfoL << "stream time invalid " << lDiff << " by ssrc " << sSSRC;
			}
		}

	}

	return Info;

}

static void parse_http_response(const SockException& ex, const Parser& res,
	const function<void(const Value&, const string&)>& fun) {
	InfoL << "http url " << res.FullUrl() << " content " << res.Content();
	if (ex) {
		auto errStr = StrPrinter << "[network err]:" << ex.what() << endl;
		fun(Json::nullValue, errStr);
		return;
	}
	if (res.Url() != "200") {
		auto errStr = StrPrinter << "[bad http status code]:" << res.Url() << endl;
		fun(Json::nullValue, errStr);
		return;
	}
	Value result;
	try {
		stringstream ss(res.Content());
		ss >> result;
	}
	catch (std::exception& ex) {
		auto errStr = StrPrinter << "[parse json failed]:" << ex.what() << endl;
		fun(Json::nullValue, errStr);
		return;
	}
	if (result["code"].asInt() != 0) {
		auto errStr = StrPrinter << "[json code]:" << "code=" << result["code"] << ",msg=" << result["msg"] << endl;
		fun(Json::nullValue, errStr);
		return;
	}
	try {
		fun(result, "");
	}
	catch (std::exception& ex) {
		auto errStr = StrPrinter << "[do hook invoker failed]:" << ex.what() << endl;
		//如果还是抛异常，那么再上抛异常
		fun(Json::nullValue, errStr);
	}
}

//void DoUpLoadFileTest()
//{
//	HttpClientSendBinary::Ptr requester = std::make_shared<HttpClientSendBinary>();
//	requester->setMethod("POST");
//	requester->setBinaryFileName("E:\\data\\streamdata\\video\\1080P.mp4");
//	//std::string url = "http://192.168.106.10:8888/onecity/bc/file/rpc/fileOperation/chunkUploadFile";
//	std::string url = "http://192.168.106.10:7777/onecity/bc/file/rpc/fileOperation/uploadFile";
//	InfoL << "HttpReqUrl " << url;
//	const function<void(const Value &, const string &)> func = NULL;
//	std::shared_ptr<Ticker> pTicker(new Ticker);
//	requester->startRequester(url, [url, func, requester, pTicker](const SockException &ex,
//		const Parser &res) mutable {
//		onceToken token(nullptr, [&]() mutable {
//			requester.reset();
//		});
//		parse_http_response(ex, res, [&](const Value &obj, const string &err) {
//			std::string str;
//			str = obj.toStyledString();
//			if (func) {
//				func(obj, err);
//			}
//			if (!err.empty()) {
//				WarnL << "hook " << url << " " << pTicker->elapsedTime() << "ms,failed" << err << ":";
//			}
//			else if (pTicker->elapsedTime() > 500) {
//				DebugL << "hook " << url << " " << pTicker->elapsedTime() << "ms,success:";
//			}
//		});
//	}, 1000);
//}

struct FtpServerInfo
{
	std::string ftp_server_ip;
	std::string ftp_server_port;
	std::string ftp_server_user;
	std::string ftp_server_password;
	std::string ftp_server_dir;
	std::string ftp_server_file_path;
};

std::string deleteFrontAndLastQuotes(std::string str)
{
	std::string tempStr = str;
	int str_pos = tempStr.find("\"");
	if (str_pos != std::string::npos)
		tempStr = tempStr.substr(str_pos + 1);
	str_pos = tempStr.rfind("\"");
	if (str_pos != std::string::npos)
		tempStr = tempStr.substr(0, str_pos);
	return tempStr;
}

string to_string(const Value& value) {
	return value.toStyledString();
}

string to_string(const HttpArgs& value) {
	return value.make();
}

const char* getContentType(const Value& value) {
	return "application/json";
}

const char* getContentType(const HttpArgs& value) {
	return "application/x-www-form-urlencoded";
}

string getVhost(const Value& value) {
	const char* key = VHOST_KEY;
	auto val = value.find(key, key + sizeof(VHOST_KEY) - 1);
	return val ? val->asString() : "";
}

string getVhost(const HttpArgs& value) {
	auto val = value.find(VHOST_KEY);
	return val != value.end() ? val->second : "";
}
#include "./EnvData/RedisWrap.h"
std::string GetEncodePushDstPrifix(std::string sApp)
{
	std::string sDstUrl = "rtmp://127.0.0.1:";
	sDstUrl += mINI::Instance()[Rtmp::kPort];
	if (sApp == APP_RTP_ENCODE_STR)
		sDstUrl += "/rtp_encode/";
	if (sApp == APP_MEDIA_PROXY_ENCODE_STR)
		sDstUrl += "/media_proxy_encode/";
	if (sApp == APP_MEDIA_PROXY_STR)
		sDstUrl += "/media_proxy/";
	if (mINI::Instance()[ReEncode::sPushDstPrefix].length()) //"rtmp://127.0.0.1:1935/live/";
	{
		sDstUrl = mINI::Instance()[ReEncode::sPushDstPrefix];
	}
	return sDstUrl;
}
std::string GetEncodePushSrcPrifix(std::string sApp)
{
	std::string sSrcUrl = "rtsp://127.0.0.1:";
	sSrcUrl += mINI::Instance()[Rtsp::kPort];
	if(sApp== APP_RTP_ENCODE_STR)
	   sSrcUrl += "/rtp/";
	if (sApp == APP_MEDIA_PROXY_ENCODE_STR)
		sSrcUrl += "/media_proxy/";

	if (mINI::Instance()[ReEncode::sPullSrcPrefix].length())// "rtsp://127.0.0.1:554/rtp/";
		sSrcUrl = mINI::Instance()[ReEncode::sPullSrcPrefix];
	return sSrcUrl;
}

void DeleteLocalFile(std::string local_file_path)
{
	//删除流媒体本地文件
	InfoL << "delete local file: " << local_file_path;
#ifdef WIN32
	std::string cmd = "del -force " + local_file_path;
#else
	std::string cmd = "rm -f " + local_file_path;
#endif // WIN32
	std::system(cmd.c_str());
}
void GetDeviceIDAndChannelIDByStreamID(std::string stream_id, std::string& device_id, std::string& channel_id)
{
	RtpProcess::Ptr rtpProcessPtr = RtpSelector::Instance().getProcess(stream_id, false);
	if (rtpProcessPtr && rtpProcessPtr->GetAppLayerDataHelper())
	{
		device_id = rtpProcessPtr->GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
		channel_id = rtpProcessPtr->GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
	}

}

void GetDeviceIDAndChannelIDByStreamIDCallID(std::string stream_id, std::string& device_id, std::string& channel_id, std::string& call_id)
{

	RtpProcess::Ptr rtpProcessPtr = RtpSelector::Instance().getProcess(stream_id, false);
	if (rtpProcessPtr && rtpProcessPtr->GetAppLayerDataHelper())
	{
		device_id = rtpProcessPtr->GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
		channel_id = rtpProcessPtr->GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
		call_id = rtpProcessPtr->GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
	}
}



std::string  GetApiHookStreamIDByRealStreamID(std::string sRealStreamID)
{

	std::string sHookStreamID = sRealStreamID;

	return sHookStreamID;
}
void  AddFfmpegSource(const string& ffmpeg_cmd_key,
	const string& src_url,
	const string& dst_url,
	int timeout_ms,
	bool enable_hls,
	bool enable_mp4,
	const function<void(const SockException& ex, const string& key)>& cb);
void AddEncodeStream(std::string  sServerAPIUrl, std::string sMediaUrl, std::string sDest, int nWidth, int nHeight)
{

	GET_CONFIG(string, api_secret, API::kSecret);
	HttpRequester::Ptr requesterPost(new HttpRequester());
	requesterPost->setMethod("POST");
	std::string sURL = sServerAPIUrl;
	HttpArgs args;
	args["secret"] = api_secret;


	Json::Value JsonCallValue;
	Json::Value cmdSrcInfo;
	Json::Value cmdMediaInfo;



	cmdMediaInfo["media_url"] = sMediaUrl;
	cmdSrcInfo["media_info"] = cmdMediaInfo;
	cmdSrcInfo["src_type"] = 2;//URL

	Json::Value jsonSDstInfo;
	Json::Value jsonDstMediaInfo;
	Json::Value jsonFileServerInfo;
	Json::Value jsonVEncodeInfo;







	jsonVEncodeInfo["codec_type"] = 1;
	jsonVEncodeInfo["width"] = nWidth;
	jsonVEncodeInfo["height"] = nHeight;


	jsonDstMediaInfo["media_url"] = sDest;


	jsonSDstInfo["dst_type"] = 2;//url push stream
	jsonSDstInfo["media_info"] = jsonDstMediaInfo;



	jsonSDstInfo["v_encode_info"] = jsonVEncodeInfo;



	JsonCallValue["dst_info"] = jsonSDstInfo;



	JsonCallValue["src_info"] = cmdSrcInfo;


	std::string sValueSend = JsonCallValue.toStyledString();

	requesterPost->setBody(sValueSend);

	requesterPost->startRequester(
		sURL, // url地址
		[requesterPost](
			const SockException& ex, // 网络相关的失败信息，如果为空就代表成功
			const Parser& parser) { // http回复body
		DebugL << "=====================HttpRequester GET===========================";
		if (ex) {
			// 网络相关的错误
			WarnL << "network err:" << ex.getErrCode() << " " << ex.what();
		}
		else {
			// 打印http回复信息
			_StrPrinter printer;
			for (auto& pr : parser.getHeader()) {
				printer << pr.first << ":" << pr.second << "\r\n";
			}
			//InfoL << "status:" << parser.Tail << "\r\n"
			//	<< "header:\r\n"
			//	<< (printer << endl) << "\r\nbody:" << parser.content();
		}
	});
}
bool GetWidthAndHeightByDstUrl(const std::string& dst_url, int& w, int& h);
void AddEncodeStreamOfStreamID(std::string sApp ,std::string sSrcStreamID, std::string sReqStreamID)
{
	GET_CONFIG(string, api_secretSelf, API::kSecret);
	GET_CONFIG(string, fileserver_url, Hook::kOnFileServer);//文件服务器地址
	GET_CONFIG(string, hook_recordresult, Hook::kOnRecordResult);//文件上传后hook地址
	GET_CONFIG(string, stream_playip, SvcRegConfig::kStreamPlayIP);
	GET_CONFIG(string, video_transfer_url, VideoTransferCfg::kVideoTransferUrl);//文件上传后hook地址
	GET_CONFIG(int , use_to_encode_real_stream, VideoTransferCfg::kUseToReEncodeRealStream);//文件上传后hook地址



	 
	 

	if (video_transfer_url.length() != 0&& use_to_encode_real_stream)
	{
		GET_CONFIG(string, cluster_ip, SvcRegConfig::kCluster_ip);
		std::string sDstUrl = "rtmp://";
		sDstUrl += cluster_ip;
		sDstUrl += ":";
		sDstUrl += mINI::Instance()[Rtmp::kPort];
       if(sApp== APP_RTP_ENCODE_STR)
		sDstUrl += "/rtp_encode/";
       else if (sApp == APP_MEDIA_PROXY_ENCODE_STR)
		sDstUrl += "/media_proxy_encode/";
 
		sDstUrl += sReqStreamID;
		sDstUrl += "?secret=";
		sDstUrl += api_secretSelf;// DestURL



		std::string sMediaUrl = "rtsp://";
		sMediaUrl += cluster_ip;
		sMediaUrl += ":";
		sMediaUrl += mINI::Instance()[Rtsp::kPort];
		  if(sApp== APP_RTP_ENCODE_STR)
		sDstUrl += "/rtp/";
       else if (sApp == APP_MEDIA_PROXY_ENCODE_STR)
		sDstUrl += "/media_proxy/";
		sMediaUrl += sReqStreamID;
		sMediaUrl += "?secret=";
		sMediaUrl += api_secretSelf;
		sMediaUrl += "/rtp/";
		sMediaUrl += sReqStreamID;
		sMediaUrl += "?secret=";
		sMediaUrl += api_secretSelf;// src URL


#ifdef _DEBUG
		sMediaUrl = "rtsp://admin:5678.com@10.55.145.229";
#endif
		int nWidth = 640;
		int nHeight = 360;
		GetWidthAndHeightByDstUrl(sReqStreamID, nWidth, nHeight);
		AddEncodeStream(video_transfer_url, sMediaUrl, sDstUrl, nWidth, nHeight);
	}
	else
	{
		std::string sDstUrl = GetEncodePushDstPrifix(sApp) + sReqStreamID; //"rtmp://127.0.0.1:1935/live/";
		std::string sSrcUrl = GetEncodePushSrcPrifix(sApp) + sSrcStreamID;// "rtsp://127.0.0.1:554/rtp/"
		InfoL << " self call AddFfmpegSource src " << sSrcUrl << " dst " << sDstUrl;
		AddFfmpegSource("", sSrcUrl, sDstUrl, 10000, 0, 0, [](const SockException& ex, const string& key) mutable
		{
		}
		);

	}
}

void  CallAIAlarmVidroRecordUpLoad(std::string sCallURl, std::string sMediaUrl,
	std::string sChannelID, std::string sDevID, std::string sCallID, std::string sFileServerUrl, std::string sHookUrl)
{
	GET_CONFIG(string, api_secret, API::kSecret);
	HttpRequester::Ptr requesterPost(new HttpRequester());
	requesterPost->setMethod("POST");
	std::string sURL = sCallURl;
	HttpArgs args;
	args["secret"] = api_secret;

	args["ffmpeg_cmd_key"] = "";
	Json::Value JsonCallValue;
	Json::Value cmdSrcInfo;
	Json::Value cmdMediaInfo;



	cmdMediaInfo["media_url"] = sMediaUrl;
	 
	
	cmdSrcInfo["src_type"] = 2;//URL E_MEDIA_DATA_SOURCE_FROM_URL_STREAM = 2,//ffmpeg支持的 url 拉流
	if (File::fileExist(sMediaUrl.c_str()) && !File::is_dir(sMediaUrl.c_str()))
	{
		cmdSrcInfo["delete_local_file_after_deal"] = 1;
		cmdSrcInfo["src_type"] = 1;//E_MEDIA_DATA_SOURCE_FROM_TYPE_LOCAL_FILE = 1,//本地文件

	}
	cmdSrcInfo["media_info"] = cmdMediaInfo;
	Json::Value jsonSDstInfo;
	Json::Value jsonMediaSinkInfo;
	Json::Value jsonFileServerInfo;
	Json::Value jsonVEncodeInfo;




	jsonFileServerInfo["channel_id"] = sChannelID;
	jsonFileServerInfo["dev_id"] = sDevID;
	jsonFileServerInfo["call_id"] = sCallID;
	jsonFileServerInfo["file_server_url"] = sFileServerUrl;
	jsonFileServerInfo["hook_result_url"] = sHookUrl;


	jsonVEncodeInfo["codec_type"] = 1;//	MEDIA_DATA_TYPE_H264 = 1,


	jsonMediaSinkInfo["file_server_info"] = jsonFileServerInfo;
	jsonMediaSinkInfo["file_server_info"] = jsonFileServerInfo;


	jsonSDstInfo["dst_type"] = 10;//E_MEDIA_DATA_DEST_TO_TYPE_FILE_SERVER_CMICT = 10,//文件服务器
	jsonSDstInfo["media_info"] = jsonMediaSinkInfo;




	
	jsonSDstInfo["media_info"] = jsonMediaSinkInfo;
	jsonSDstInfo["v_encode_info"] = jsonVEncodeInfo;
	JsonCallValue["work_time"] = 180;


	JsonCallValue["dst_info"] = jsonSDstInfo;



	JsonCallValue["src_info"] = cmdSrcInfo;


	std::string sValueSend = JsonCallValue.toStyledString();

	requesterPost->setBody(sValueSend);

	requesterPost->startRequester(
		sURL, // url地址
		[requesterPost](
			const SockException& ex, // 网络相关的失败信息，如果为空就代表成功
			const Parser& parser) { // http回复body
		DebugL << "=====================HttpRequester GET===========================";
		if (ex) {
			// 网络相关的错误
			WarnL << "network err:" << ex.getErrCode() << " " << ex.what();
		}
		else {
			// 打印http回复信息
			_StrPrinter printer;
			for (auto& pr : parser.getHeader()) {
				printer << pr.first << ":" << pr.second << "\r\n";
			}
			//InfoL << "status:" << parser.Tail << "\r\n"
			//	<< "header:\r\n"
			//	<< (printer << endl) << "\r\nbody:" << parser.content();
		}
	});
}
void  CallAIAlarmVidroRecordUpLoad(std::string sStreamID, std::string sChannelID, std::string sDevID, std::string sCallID)
{
	GET_CONFIG(string, stream_playip, SvcRegConfig::kCluster_ip);
	GET_CONFIG(string, api_secretSelf, API::kSecret);
	std::string sMediaUrl =   "rtmp://" + stream_playip + ":" + mINI::Instance()[Rtmp::kPort] + "/rtp/" + sStreamID + "?secret=" + api_secretSelf;
	if (File::fileExist(sStreamID.c_str())&&!File::is_dir(sStreamID.c_str()))
	{
		sMediaUrl = sStreamID;//如果是本地文件
	}
	else
	{
#ifdef _DEBUG
	sMediaUrl = "rtsp://admin:5678.com@10.55.145.229";
#endif
	}
	GET_CONFIG(string, fileserver_url, Hook::kOnFileServer);//文件服务器地址
	GET_CONFIG(string, hook_recordresult, Hook::kOnRecordResult);//文件上传后hook地址
	GET_CONFIG(string, video_transfer_url, VideoTransferCfg::kVideoTransferUrl);//文件服务器地址
	if(video_transfer_url.length())
		CallAIAlarmVidroRecordUpLoad(video_transfer_url, sMediaUrl, sChannelID, sDevID, sCallID, fileserver_url, hook_recordresult);
}
void  UpLoadRecordFile(std::string sFilePath, RecordInfo recordInfo )
{
	GET_CONFIG(string, stream_playip, SvcRegConfig::kCluster_ip);
	GET_CONFIG(string, api_secretSelf, API::kSecret);
	std::string sMediaUrl  ;
	if (File::fileExist(sFilePath.c_str()) && !File::is_dir(sFilePath.c_str()))
	{
		sMediaUrl = sFilePath;
	}
	else
	{
#ifdef _DEBUG
		sMediaUrl = "rtsp://admin:5678.com@10.55.145.229";
#endif
	}
	GET_CONFIG(string, fileserver_url, Hook::kOnFileServer);//文件服务器地址
	GET_CONFIG(string, hook_recordresult, Hook::kOnRecordResult);//文件上传后hook地址
	GET_CONFIG(string, video_transfer_url, VideoTransferCfg::kVideoTransferUrl);//文件上传后hook地址
	if (video_transfer_url.length())
	{
		//CallAIAlarmVidroRecordUpLoad(video_transfer_url, sMediaUrl, sChannelID, sDevID, sCallID, fileserver_url, hook_recordresult);
	}


	Json::Value JsonCallValue;
	Json::Value jsonSrcInfo;
	Json::Value cmdMediaInfo;


	Json::Value jsonSDstInfo;
	Json::Value jsonDstMediaInfoInfo;
	Json::Value jsonUoLoadResultHookInfo;

	Json::Value jsonMediaSinkInfo;
	Json::Value jsonFileServerInfo;
	Json::Value jsonVEncodeInfo;

	/* 构建 src_info 开始   */
	cmdMediaInfo["media_url"] = sMediaUrl;
	if (File::fileExist(sMediaUrl.c_str()) && !File::is_dir(sMediaUrl.c_str()))
	{
		jsonSrcInfo["delete_local_file_after_deal"] = 1;
		jsonSrcInfo["src_type"] = 1;//E_MEDIA_DATA_SOURCE_FROM_TYPE_LOCAL_FILE = 1,//本地文件

	}
	else
	{
		jsonSrcInfo["src_type"] = 2;//URL E_MEDIA_DATA_SOURCE_FROM_URL_STREAM = 2,//ffmpeg支持的 url 拉流
	}
	jsonSrcInfo["media_info"] = cmdMediaInfo;

	/* 构建 src_info 结束   */


	/* 构建 dst_info 开始   */
     jsonSDstInfo["dst_type"] = 10;//E_MEDIA_DATA_DEST_TO_TYPE_FILE_SERVER_CMICT = 10,//文件服务器
	 
	 if(recordInfo.recodrInfoAppLayerData.eRecrodReason== E_MEDIA_RECORD_REASON_YANGGUANG_CAIGOU)
	    jsonFileServerInfo["type"] = 3;//AWS 服务器
	 else  if (recordInfo.recodrInfoAppLayerData.eRecrodReason == E_MEDIA_RECORD_REASON_AI_ALARM)
		 jsonFileServerInfo["type"] = 3;//AWS 服务器
	 jsonFileServerInfo["url"] = "";
	 jsonFileServerInfo["user_name"] = "";//默认设置为空 先有对应的服务自己去设置默认的信息
	 jsonFileServerInfo["password"] = "";
	 jsonFileServerInfo["bucket"] = "";

      jsonDstMediaInfoInfo["file_server_info"] = jsonFileServerInfo;

	  jsonUoLoadResultHookInfo["hook_result_url"] = hook_recordresult;
	 
	   Json::Value jsonAppLyaerData;
	   jsonAppLyaerData["channel_id"] = recordInfo.recodrInfoAppLayerData.sChannelID;
	   jsonAppLyaerData["dev_id"] = recordInfo.recodrInfoAppLayerData.sDeviceID;
	   jsonAppLyaerData["call_id"] = recordInfo.recodrInfoAppLayerData.sCallId;
	   jsonAppLyaerData["record_id"] = recordInfo.recodrInfoAppLayerData.sRecordId;
	   jsonAppLyaerData["start_time"] = recordInfo.recodrInfoAppLayerData.sStartTime;
	   jsonAppLyaerData["end_time"] = recordInfo.recodrInfoAppLayerData.sEndTime;
	   jsonAppLyaerData["record_reason"] = recordInfo.recodrInfoAppLayerData.eRecrodReason;

	   jsonUoLoadResultHookInfo["app_layer_data"] = jsonAppLyaerData;

	   jsonDstMediaInfoInfo["hook_result_info"] = jsonUoLoadResultHookInfo;


	   jsonVEncodeInfo["codec_type"] = 1;//	MEDIA_DATA_TYPE_H264 = 1,



	
 

	jsonSDstInfo["media_info"] = jsonDstMediaInfoInfo;
	jsonSDstInfo["v_encode_info"] = jsonVEncodeInfo;
 


	JsonCallValue["dst_info"] = jsonSDstInfo;
	JsonCallValue["src_info"] = jsonSrcInfo;


	std::string sValueSend = JsonCallValue.toStyledString();
	InfoL << "will upload file data" << sValueSend << "server url"<< video_transfer_url;

	HttpRequester::Ptr requesterPost(new HttpRequester());
	requesterPost->setMethod("POST");
 
	if (video_transfer_url.length())
	{
		std::string sURL = video_transfer_url;
		requesterPost->setBody(sValueSend);

		requesterPost->startRequester(
			sURL, // url地址
			[requesterPost](
				const SockException& ex, // 网络相关的失败信息，如果为空就代表成功
				const Parser& parser) { // http回复body
					DebugL << "=====================HttpRequester GET===========================";
					if (ex) {
						// 网络相关的错误
						WarnL << "network err:" << ex.getErrCode() << " " << ex.what();
					}
					else {
						// 打印http回复信息
						_StrPrinter printer;
						for (auto& pr : parser.getHeader()) {
							printer << pr.first << ":" << pr.second << "\r\n";
						}
						//InfoL << "status:" << parser.Tail << "\r\n"
						//	<< "header:\r\n"
						//	<< (printer << endl) << "\r\nbody:" << parser.content();
					}
			});
	}
}


#ifdef _WIN32
#define TEST_ADD_VIDEO_TASK
#endif
bool InitSipInviteInfo(std::string sJsonData)
{

	/*ssrc_invite   邀请的十进制的ssrc
	   ssrc_response 下级返回的十进制ssrc

	   invite_stream  ssrc_invite转16进制
	   response_stream    下级返回的十进制ssrc的16进制
	   device_id  平台编码
	   channel_id  通道编码
	   device_name   平台名称
	   channel_name   通道名称

	   url_stream{ deviceId }_{ channelId }*/

	Json::Reader jsonParser;
	Json::Value jsonRoot;
	bool bRet = jsonParser.parse(sJsonData, jsonRoot);;
	if (bRet)
	{

		std::string sSvrIPPort;
		std::string sSSRCInviteDec;
		std::string sSSRCAckDec;


		std::string sSSRCInviteHex;
		std::string sSSRCAckHex;

		std::string sDeviceID;
		std::string sChannelID;

		std::string sDeviceName;
		std::string sChannelName;

		std::string sApiHookStreamID;

		std::string sType;//live   playback  downlaod 

		std::string sCallId;
		bool recordVideo = false;
		GET_CONFIG(int, stream_none_reader_delay, General::kStreamNoneReaderDelayMS);

		long long   nNoReaderDelayTimeInJson = 0;
		E_MEDIA_CREATE_REASON  nCallReason = E_MEDIA_CREATE_REASON_UNKOWN;
		nNoReaderDelayTimeInJson = jsonRoot["noreader_delaytime"].asInt64();
		InfoL << "nonerea_derdelay_time" << nNoReaderDelayTimeInJson;
		if (nNoReaderDelayTimeInJson <= 0)
			nNoReaderDelayTimeInJson = stream_none_reader_delay;
		if (nNoReaderDelayTimeInJson <= 0)
			nNoReaderDelayTimeInJson = 18000;
		if (jsonRoot.isMember("record"))
			recordVideo = jsonRoot["record"].asInt();
		else
			recordVideo = false;

		if (jsonRoot.isMember("url_stream"))
		{
			sSvrIPPort = jsonRoot["ip"].asString() + ":" + jsonRoot["port"].asString();
			sSSRCInviteDec = jsonRoot["ssrc_invite"].asString();
			sSSRCAckDec = jsonRoot["ssrc_response"].asString();


			sSSRCInviteHex = jsonRoot["invite_stream"].asString();
			sSSRCAckHex = jsonRoot["response_stream"].asString();

			sDeviceID = jsonRoot["device_id"].asString();
			sChannelID = jsonRoot["channel_id"].asString();

			sDeviceName = jsonRoot["device_name"].asString();
			sChannelName = jsonRoot["channel_name"].asString();

			sApiHookStreamID = jsonRoot["url_stream"].asString();

			sType = jsonRoot["type"].asString();//live   playback  downlaod 
			sCallId = jsonRoot["call_id"].asString();
			
			int  nValue = jsonRoot["call_reason"].asInt();
			if (nValue != E_MEDIA_CREATE_REASON_DIALING_TEST)
				nValue = E_MEDIA_CREATE_REASON_NORMAL_CALL;
			nCallReason = (E_MEDIA_CREATE_REASON)nValue;

		}
		else
		{
			sSvrIPPort = jsonRoot["ip"].asString() + ":" + jsonRoot["port"].asString();



			sSSRCInviteHex = jsonRoot["ssrc_invite"].asString();
			sSSRCAckHex = jsonRoot["ssrc"].asString();

			sSSRCInviteDec = std::to_string(HexStrToInt(sSSRCInviteHex));
			sSSRCAckDec = std::to_string(HexStrToInt(sSSRCAckHex));

			sDeviceID = jsonRoot["deviceId"].asString();
			sChannelID = jsonRoot["channelId"].asString();

			sDeviceName = jsonRoot["devName"].asString();
			sChannelName = jsonRoot["channelName"].asString();

			sApiHookStreamID = sSSRCAckHex;

			sType = jsonRoot["type"].asString();//live   playback  downlaod 
			sCallId = jsonRoot["call_id"].asString();
			int  nValue = jsonRoot["call_reason"].asInt();
			if (nValue != E_MEDIA_CREATE_REASON_DIALING_TEST)
				nValue = E_MEDIA_CREATE_REASON_NORMAL_CALL;
			nCallReason = (E_MEDIA_CREATE_REASON)nValue;

		}
#ifdef _MSC_VER
		sDeviceName = strCoding::UTF8ToGB2312(sDeviceName);
		sChannelName = strCoding::UTF8ToGB2312(sChannelName);
#endif
		lock_guard<recursive_mutex> lck(g_SipInviteInfoMapMutex);
		RemoveInvalidSipInviteInfo(sApiHookStreamID);
		_tagSipInviteInfo* pFind = g_SipInviteInfoMap[sSSRCInviteHex];
		if (pFind == NULL)
		{
			pFind = new _tagSipInviteInfo;
			g_SipInviteInfoMap[sSSRCInviteHex] = pFind;
		}

		pFind->sApiHookStreamID = sApiHookStreamID;

		pFind->sSSRCInvite_Dec = sSSRCInviteDec;
		pFind->sSSRCACK_Dec = sSSRCAckDec;


		pFind->sSSRCInvite_Hex = sSSRCInviteHex;
		pFind->sSSRCACK_Hex = sSSRCAckHex;

		pFind->sChannelID = sChannelID;
		pFind->sDeviceID = sDeviceID;
		pFind->sDevName = sDeviceName;
		pFind->sChannelName = sChannelName;


		pFind->sAllValueInStorage = sJsonData;
		pFind->sType = sType;
		pFind->sCallId = sCallId;
		pFind->serverIPPort = sSvrIPPort;
		pFind->m_bEncode = jsonRoot["encode"].asInt();
		pFind->m_bUsed = false;
		pFind->nNoReaderDelayTime = nNoReaderDelayTimeInJson;
		pFind->llLastUpdateTime = time(nullptr);
		pFind->llLastUpdateTimeMs = getCurrentMillisecond();
		pFind->callReason = nCallReason;
		pFind->bRecordVideo = recordVideo;
		if (pFind->bRecordVideo)
		{
			Json::Value  jsonRecordInfo = jsonRoot["recordInfo"];
			if (jsonRecordInfo.isString())
			{
				std::stringstream ss(jsonRoot["recordInfo"].asString());
				ss >> jsonRecordInfo;
			}
			if (jsonRecordInfo.isObject())
			{
				pFind->eRecrodReason = (E_MEDIA_RECORD_REASON)jsonRecordInfo["transcribeType"].asInt();
				pFind->recordInfo.sStartTime = jsonRecordInfo["starttime"].asString();
				pFind->recordInfo.sEndTime = jsonRecordInfo["endtime"].asString();
				pFind->recordInfo.sRecordId = jsonRecordInfo["recordId"].asString();
				pFind->recordInfo.sName = jsonRecordInfo["transcribeTypeName"].asString();
				pFind->recordInfo.eRecrodReason = pFind->eRecrodReason;
				pFind->recordInfo.sCallId = sCallId;
				pFind->recordInfo.sDeviceID = sDeviceID;
				pFind->recordInfo.sDevName = sDeviceName;
				pFind->recordInfo.sChannelID = sChannelID;
				pFind->recordInfo.sChannelName = sChannelName;
				if (pFind->recordInfo.sEndTime.length())
					pFind->nRecordSecond = CalculateTimeDifference(pFind->recordInfo.sStartTime, pFind->recordInfo.sEndTime);
			}
		}
		if (nCallReason == E_MEDIA_CREATE_REASON_DIALING_TEST)
		{
			GET_CONFIG(int, stream_none_reader_delay2, General::kDialTestStreamNoneReaderDelayMS);
			pFind->nNoReaderDelayTime = stream_none_reader_delay2;
		}
		jsonRoot["last_update_time"] = (Json::UInt64)pFind->llLastUpdateTime;
#ifdef _DEBUG
		if (pFind->bRecordVideo)
		{
			CallAIAlarmVidroRecordUpLoad(sApiHookStreamID, sChannelID, sDeviceID, sCallId);
		}
		if (pFind->m_bEncode)
		{
			AddEncodeStreamOfStreamID(APP_RTP_ENCODE_STR,  sApiHookStreamID, sApiHookStreamID);//自动添加压缩流

		}
#endif
	}
	InfoL << " init sipInfo" << sJsonData;

	return true;
}
int  ChangeStreamNoReaderDelayTime(std::string sJsonData, long long& nOldTime, long long& nNewTime, Json::Value& val)
{
	Json::Reader jsonParser;
	Json::Value jsonRoot;
	bool bRet = jsonParser.parse(sJsonData, jsonRoot);;
	int nRet = 0;
	if (bRet)
	{
		std::string 	sApiHookStreamID = jsonRoot["url_stream"].asString();
		GET_CONFIG(int, stream_none_reader_delay, General::kStreamNoneReaderDelayMS);

		long long  nNoReaderDelayTimeInJson = nNoReaderDelayTimeInJson = jsonRoot["noreader_delaytime"].asInt64();
		if (nNoReaderDelayTimeInJson <= 0)
			nNoReaderDelayTimeInJson = stream_none_reader_delay;
		if (nNoReaderDelayTimeInJson <= 0)
			nNoReaderDelayTimeInJson = 18000;
		RtpProcess::Ptr rtpProcessPtr = RtpSelector::Instance().getProcess(sApiHookStreamID, false);
		if (!rtpProcessPtr)
		{
			nRet = NOT_FOUND_STREAM;

		}
		else
		{
			nOldTime = rtpProcessPtr->m_nNoReaderDelayTime;
			rtpProcessPtr->m_nNoReaderDelayTime = nNoReaderDelayTimeInJson;
			nNewTime = rtpProcessPtr->m_nNoReaderDelayTime;
			nRet = 0;
		}

	}
	else
		nRet = NOT_INVALID_JSON_DATA;
	Json::Value jsonRet;
	jsonRet["code"] = nRet;
	if (nRet == 0)
	{
		jsonRet["msg"] = "success";
		jsonRet["oldDelayTime"] = nOldTime;
		jsonRet["newDelayTime"] = nNewTime;
	}
	else if (nRet == NOT_INVALID_JSON_DATA)
		jsonRet["msg"] = "Invalid Json Data";
	else if (nRet == NOT_FOUND_STREAM)
		jsonRet["msg"] = "Not Found Stream";
	else
		jsonRet["msg"] = "unkown  error ";
	val = jsonRet;
	return nRet;
}

std::string ReplaceUrlIPPort(std::string sUrlOrg, std::string sIPPort)
{
	auto protocol = FindField(sUrlOrg.data(), NULL, "://");
	uint16_t defaultPort;
	bool isHttps;
	std::string sRet;

	if (strcasecmp(protocol.data(), "http") == 0)
	{
		defaultPort = 80;
		isHttps = false;
		sRet = "http://";
	}
	else if (strcasecmp(protocol.data(), "https") == 0)
	{
		defaultPort = 443;
		isHttps = true;
		sRet = "https://";
	}
	else
	{
		auto strErr = StrPrinter << "非法的协议:" << protocol << endl;
		return "";
	}
	auto host = FindField(sUrlOrg.data(), "://", "/");
	if (host.empty())
	{
		host = FindField(sUrlOrg.data(), "://", NULL);
	}
	std::string _path = FindField(sUrlOrg.data(), host.data(), NULL);
	if (_path.empty())
	{
		_path = "/";
	}
	sRet += sIPPort;
	sRet += _path;
	return sRet;
}
std::string GetLastValueBySpliteFlag(std::string sValue, std::string sFlag)
{
	std::string sRet = sValue;
	int nPos = sValue.find_last_of("_");
	if (nPos != -1)
	{
		sRet = sValue.substr(nPos + 1, sValue.length() - nPos - 1);
	}
	return sRet;
}
string GetSSRCHexByStreamID(std::string sStreamID)
{
	std::string sSSRC = GetLastValueBySpliteFlag(sStreamID, "_");
	return sSSRC;
}



std::string GetOriginStreamIdByEncodeStreamId(const std::string& sEncodeStreamId)
{
	std::string temp = sEncodeStreamId;
	int count = 0;
	int index = 0;
	while (index < sEncodeStreamId.length())
	{
		if (sEncodeStreamId.at(index) == '_')
		{
			if (count == 2)
			{
				return temp.substr(0, index);
			}
			count++;
		}
		index++;
	}
	return temp;
}



void do_hook(const string& url, ArgsType& body, const function<void(const Json::Value&, const std::string&)>& func, std::string sHookKey)
{
	std::string sBodyValue = body.toStyledString();
	InfoL << " will hook key" << sHookKey << " value " << sBodyValue;
	std::string sKeyTopic = GetTopicOfHookKey(sHookKey);
	std::map<std::string, std::string> hookNatsMap;
	std::string sStreamID = body["stream"].asString();
	std::string sServerIPPort;

	if (sKeyTopic.length())
	{
		Json::Value jsonWrap = GetWrapJson(body, NATS_MSG_TYPE_REQUEST, sKeyTopic);
		do_nats_hook(sKeyTopic, jsonWrap, func);
	}
	else
	{
		do_http_hook(url, body, func);
	}
	sBodyValue = body.toStyledString();
	InfoL << "   hooked  key" << sHookKey << " value " << sBodyValue;

}

void do_http_hook(const string& url, const ArgsType& body, const function<void(const Value&, const string&)>& func) {
	GET_CONFIG(float, hook_timeoutSec, Hook::kTimeoutSec);
	const_cast<ArgsType&>(body)["mediaServerId"] = sMediaServerID;
	HttpRequester::Ptr requester(new HttpRequester);
	requester->setMethod("POST");
	auto bodyStr = to_string(body);
	requester->setBody(bodyStr);
	requester->addHeader("Content-Type", getContentType(body));
	auto vhost = getVhost(body);
	if (!vhost.empty()) {
		requester->addHeader("X-VHOST", vhost);
	}
	std::shared_ptr<Ticker> pTicker(new Ticker);
	InfoL << "HttpReqUrl " << url << "send " << body.toStyledString();
	requester->startRequester(url, [url, func, bodyStr, requester, pTicker](const SockException& ex,
		const Parser& res) mutable {
		onceToken token(nullptr, [&]() mutable {
			requester.reset();
		});
		parse_http_response(ex, res, [&](const Value& obj, const string& err) {
			if (func) {
				func(obj, err);
			}
			if (!err.empty()) {
				WarnL << "hook " << url << " " << pTicker->elapsedTime() << "ms,failed" << err << ":" << bodyStr;
			}
			else if (pTicker->elapsedTime() > 500) {
				DebugL << "hook " << url << " " << pTicker->elapsedTime() << "ms,success:" << bodyStr;
			}
		});
	}, hook_timeoutSec);
}

static ArgsType make_json(const MediaInfo& args) {
	ArgsType body;
	body["schema"] = args._schema;
	body[VHOST_KEY] = args._vhost;
	body["app"] = args._app;
	body["stream"] = args._streamid;
	body["params"] = args._param_strs;
	if (args._app == "rtp")
	{
		RtpProcess::Ptr rtpProcessPtr = RtpSelector::Instance().getProcess(args._streamid, false);
		if (rtpProcessPtr && rtpProcessPtr->GetAppLayerDataHelper())//
		{
			body["callId"] = rtpProcessPtr->GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);

		}
	}

	return body;
}

void  DelFfmpegSource(std::string dst_url);
static void reportServerStarted() {
	GET_CONFIG(bool, hook_enable, Hook::kEnable);
	GET_CONFIG(string, hook_server_started, Hook::kOnServerStarted);
	if (!hook_enable || hook_server_started.empty()) {
		return;
	}

	ArgsType body;
	for (auto& pr : mINI::Instance()) {
		body[pr.first] = (string&)pr.second;
	}
	std::string sValue = body.toStyledString();
	//执行hook
	do_hook(hook_server_started, body, nullptr, Hook::kOnServerStarted);
}

// 服务器定时保活定时器
static Timer::Ptr g_keepalive_timer;
static void reportServerKeepalive() {
	GET_CONFIG(bool, hook_enable, Hook::kEnable);
	GET_CONFIG(string, hook_server_keepalive, Hook::kOnServerKeepalive);
	if (!hook_enable || hook_server_keepalive.empty()) {
		return;
	}

	GET_CONFIG(float, alive_interval, Hook::kAliveInterval);
	g_keepalive_timer = std::make_shared<Timer>(alive_interval, []() {
		getStatisticJson([](const Value& data) mutable {
			ArgsType body;
			body["data"] = data;
			//执行hook
			do_http_hook(hook_server_keepalive, body, nullptr);
		});
		return true;
	}, nullptr);
}

static const string kEdgeServerParam = "edge=1";

static string getPullUrl(const string& origin_fmt, const MediaInfo& info) {
	char url[1024] = { 0 };
	if ((ssize_t)origin_fmt.size() > snprintf(url, sizeof(url), origin_fmt.data(), info._app.data(), info._streamid.data())) {
		WarnL << "get origin url failed, origin_fmt:" << origin_fmt;
		return "";
	}
	//告知源站这是来自边沿站的拉流请求，如果未找到流请立即返回拉流失败
	return string(url) + '?' + kEdgeServerParam + '&' + VHOST_KEY + '=' + info._vhost + '&' + info._param_strs;
}

static void pullStreamFromOrigin(const vector<string>& urls, size_t index, size_t failed_cnt, const MediaInfo& args,
	const function<void()>& closePlayer) {

	GET_CONFIG(float, cluster_timeout_sec, Cluster::kTimeoutSec);
	auto url = getPullUrl(urls[index % urls.size()], args);
	auto timeout_sec = cluster_timeout_sec / urls.size();
	InfoL << "pull stream from origin, failed_cnt: " << failed_cnt << ", timeout_sec: " << timeout_sec << ", url: " << url;

	ProtocolOption option;
	option.enable_hls = option.enable_hls || (args._schema == HLS_SCHEMA);
	option.enable_mp4 = false;

	addStreamProxy(args._vhost, args._app, args._streamid, url, -1, option, Rtsp::RTP_TCP, timeout_sec,
		[=](const SockException& ex, const string& key) mutable {
		if (!ex) {
			return;
		}
		//拉流失败
		if (++failed_cnt == urls.size()) {
			//已经重试所有源站了
			WarnL << "pull stream from origin final failed: " << url;
			closePlayer();
			return;
		}
		pullStreamFromOrigin(urls, index + 1, failed_cnt, args, closePlayer);
	});
}
std::string GetSnapRootCfg();
#include "FFmpegSource.h"


void  GrabAndUploadPic(mediakit::MediaSource& sender)
{



	if (sender.getId().substr(0, 4) != "live")
		return;


	std::string sSenderMediaID = sender.getId();

	std::string device_id, channel_id, call_id;
	call_id = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
	channel_id = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
	device_id = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);

	string  snap_root = GetSnapRootCfg();
	GET_CONFIG(string, hook_screenshot_result, Hook::kOnScreenShotResult);
	if (hook_screenshot_result.length() == 0)
		return;
	//if (hook_screenshot_result.length() > 10)
	{
		std::string sPicName = snap_root + "/" + device_id + "_" + channel_id + ".jpeg";
		bool have_old_snap = false, res_old_snap = false;
		int expire_sec = 10;
		auto scan_path = exeDir() + snap_root + "/" + device_id + "_" + channel_id + "/";
		string new_snap = StrPrinter << scan_path << time(NULL) << ".jpeg";
		File::scanDir(scan_path, [&](const string& path, bool isDir) {
			if (isDir || !end_with(path, ".jpeg")) {

				return false;
			}

			//找到截图
			auto tm = FindField(path.data() + scan_path.size(), nullptr, ".jpeg");
			if (atoll(tm.data()) + expire_sec < time(NULL)) {
				//截图已经过期，改名，以便再次请求时，可以返回老截图
				rename(path.data(), new_snap.data());
				have_old_snap = true;
				return true;
			}

			//截图存在，且未过期，那么返回之
			res_old_snap = true;
			//responseSnap(path, allArgs.getParser().getHeader(), invoker);
			//中断遍历
			return false;
		});

		if (res_old_snap) {
			//已经回复了旧的截图
			return;
		}

		//无截图或者截图已经过期
		if (!have_old_snap) {
			//无过期截图，生成一个空文件，目的是顺便创建文件夹路径
			//同时防止在FFmpeg生成截图途中不停的尝试调用该api多次启动FFmpeg进程
			auto file = File::create_file(new_snap.data(), "wb");
			if (file) {
				fclose(file);
			}
		}

		//启动FFmpeg进程，开始截图，生成临时文件，截图成功后替换为正式文件
		auto new_snap_tmp = new_snap + ".tmp";
		std::string sRtmpUrl = "rtmp://127.0.0.1:";
		sRtmpUrl += mINI::Instance()[Rtmp::kPort];
		sRtmpUrl += "/";
		sRtmpUrl += sender.getId();
		FFmpegSnap::makeSnap(sRtmpUrl, new_snap_tmp, 10, [call_id, sRtmpUrl, device_id, channel_id, sSenderMediaID, new_snap, new_snap_tmp](bool success, const string& err_msg) {
			if (!success) {
				//生成截图失败，可能残留空文件
				File::delete_file(new_snap_tmp.data());
				InfoL << " ffmpeg sapshot fail rtsp url" << sRtmpUrl << "reason " << err_msg;
			}
			else {
				//临时文件改成正式文件
				File::delete_file(new_snap.data());
				rename(new_snap_tmp.data(), new_snap.data());
				InfoL << " ffmpeg sapshot succ  rtmp url" << sRtmpUrl << "reason " << err_msg;
				//uploadPicFile(hook_screenshot_result,sDevID,sChannelID,0,new_snap);
				GET_CONFIG(string, hook_fileserver, Hook::kOnFileServer);
				GET_CONFIG(string, hook_snapshotResult, Hook::kOnScreenShotResult);
				GET_CONFIG(float, hook_timeoutSec, Hook::kTimeoutSec);
				GET_CONFIG(int, interface_type, SvcRegConfig::kFileServerInterfaceType);
				if (hook_fileserver.length() && hook_snapshotResult.length())
				{
					SendFileToFileServerMgr::UploadFileInfo mgr_info;
					mgr_info.local_file_path = new_snap;
					mgr_info.stream_id = sSenderMediaID;
					mgr_info.device_id = device_id;
					mgr_info.channel_id = channel_id;
					mgr_info.call_id = call_id;
					mgr_info.apt_stream_id = sSenderMediaID;
					mgr_info.file_server_url = hook_fileserver;
					mgr_info.waite_time = hook_timeoutSec;
					mgr_info.post_type = SendFileToFileServerMgr::FileServerInterfaceType(interface_type);

					SendFileToFileServerMgr::AysnUploadFileToFileServer(mgr_info, [new_snap, sSenderMediaID, device_id, channel_id, call_id](std::string& result_url, int& error_code, std::string& error_msg) {

						GET_CONFIG(std::string, hook_snapshotResult, Hook::kOnScreenShotResult);
						std::string sHookUrl = hook_snapshotResult;
						if (hook_snapshotResult.length() == 0)
						{
							InfoL << "SendFileToFileServerMgr can't get hook_snapshotResult from config, will return";
						}
						Json::Value body;
						body["callId"] = call_id;
						body["deviceId"] = device_id;
						body["channelId"] = channel_id;
						body["code"] = error_code;
						body["msg"] = error_msg;
						body["url"] = result_url;

						std::string strbody = body.toStyledString();
						InfoL << "do hook on_snap_result : " << sHookUrl << "body:" << strbody;
						//执行hook
						do_hook(sHookUrl, body, [sHookUrl, strbody](const Json::Value& obj, const std::string& err) {
							std::string msg = obj.toStyledString();
							InfoL << " do hook on_snap_result: " << sHookUrl << " body " << strbody << " ret " << msg << " error info" << err;
						}, Hook::kOnScreenShotResult);

						DeleteLocalFile(new_snap);
					});

				}
			}

		});
	}
}

bool IsInWhiteList(const std::string& ip)
{
	std::string strWhiteList = mINI::Instance()[General::kTokenCheckWhiteList];
	size_t idx = strWhiteList.find(ip);
	if (idx != string::npos)
	{
		return true;
	}
	else
	{
		return false;
	}
}

#ifdef WIN32
#ifdef _DEBUG
#define TEST_LOCAL_HOOK  1
#endif
#endif 
#define REALM "realm_CMCC_V_GROUP"
void initLocalEventListener() {
	static onceToken s_token([]() {
		//监听kBroadcastOnGetRtspRealm事件决定rtsp链接是否需要鉴权(传统的rtsp鉴权方案)才能访问
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastOnGetRtspRealm,
		[](BroadcastOnGetRtspRealmArgs) {
		auto body = make_json(args);
		std::string sValue = body.toStyledString();
		DebugL << "RTSP是否需要鉴权事件：" << args._schema << " " << args._vhost << " "
			<< args._app << " " << args._streamid << " "
			<< args._param_strs;
		if (string("1") == args._streamid) {
			// live/1需要认证
			//该流需要认证，并且设置realm
			invoker(REALM);
		}
		else {
			//有时我们要查询redis或数据库来判断该流是否需要认证，通过invoker的方式可以做到完全异步
			//该流我们不需要认证
			invoker("");
		}
	});

	//监听kBroadcastOnRtspAuth事件返回正确的rtsp鉴权用户密码
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastOnRtspAuth, [](BroadcastOnRtspAuthArgs) {
		DebugL << "RTSP播放鉴权:" << args._schema << " " << args._vhost << " " << args._app << " " << args._streamid
			<< " " << args._param_strs;
		DebugL << "RTSP用户：" << user_name << (must_no_encrypt ? " Base64" : " MD5") << " 方式登录";
		auto body = make_json(args);
		std::string sValue = body.toStyledString();
		invoker(false, "");

	});


	//监听rtsp/rtmp推流事件，返回结果告知是否有推流权限
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastMediaPublish, [](BroadcastMediaPublishArgs) {
		DebugL << "推流鉴权：" << args._schema << " " << args._vhost << " " << args._app << " " << args._streamid << " "
			<< args._param_strs;
		invoker("", ProtocolOption());//鉴权成功
		//invoker("this is auth failed message");//鉴权失败
	});

	//监听rtsp/rtsps/rtmp/http-flv播放事件，返回结果告知是否有播放权限(rtsp通过kBroadcastOnRtspAuth或此事件都可以实现鉴权)
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastMediaPlayed, [](BroadcastMediaPlayedArgs) {
		DebugL << "播放鉴权:" << args._schema << " " << args._vhost << " " << args._app << " " << args._streamid << " "
			<< args._param_strs;
		invoker("");//鉴权成功
		//invoker("this is auth failed message");//鉴权失败
	});

	//shell登录事件，通过shell可以登录进服务器执行一些命令
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastShellLogin, [](BroadcastShellLoginArgs) {
		DebugL << "shell login:" << user_name << " " << passwd;
		invoker("");//鉴权成功
		//invoker("this is auth failed message");//鉴权失败
	});

	//监听rtsp、rtmp源注册或注销事件；此处用于测试rtmp保存为flv录像，保存在http根目录下
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastMediaChanged, [](BroadcastMediaChangedArgs) {
		if (sender.getSchema() == RTMP_SCHEMA && sender.getApp() == "live") {

		}
		if (bRegist)
		{
			if (sender.getApp() == "rtp" && sender.getSchema() == RTSP_SCHEMA)
			{
				int nMediaReEncode = (int)mINI::Instance()[ReEncode::mediaReEncode];

				if (nMediaReEncode)
				{
					std::string sSrcUrl = GetEncodePushSrcPrifix(APP_RTP_ENCODE_STR) + sender.getId();// "rtsp://127.0.0.1:554/rtp/";

					std::string sHookID = sender.getId();
					std::string sDstUrl = GetEncodePushDstPrifix(APP_RTP_ENCODE_STR) + sHookID; //"rtmp://127.0.0.1:1935/live/";

					AddFfmpegSource("", sSrcUrl, sDstUrl, 10000, 0, 0, [](const SockException& ex, const string& key) mutable
					{

					}
					);
				}
			}
			if (sender.getApp() == "rtp" && sender.getSchema() == RTMP_SCHEMA)
			{
				GrabAndUploadPic(sender);
			}

		}
		else
		{

		}

		if (!bRegist)
		{
			if (sender.getSchema() == RTMP_SCHEMA)
			{
				int nAlive = 0;
				int nValue = 0;
				//TODO sender.GetProperty(PID_RECV_MEDIA_TIMEOUT, &nValue, sizeof(int));
				auto process = RtpSelector::Instance().getProcess(sender.getId(), false);

				ArgsType body;
				body["recv_timeout"] = nValue;
			}
		}
	});

	//监听播放失败(未找到特定的流)事件
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastNotFoundStream,
		[](BroadcastNotFoundStreamArgs) {
		/**
		* 你可以在这个事件触发时再去拉流，这样就可以实现按需拉流
		* 拉流成功后，CMICT_MediaKit会把其立即转发给播放器(最大等待时间约为5秒，如果5秒都未拉流成功，播放器会播放失败)
		*/
		auto body = make_json(args);
		std::string sValue = body.toStyledString();
		DebugL << "未找到流事件:" << args._schema << " " << args._vhost << " "
			<< args._app << " " << args._streamid << " "
			<< args._param_strs;
	});


	//监听播放或推流结束时消耗流量事件
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastFlowReport, [](BroadcastFlowReportArgs) {
		DebugL << "播放器(推流器)断开连接事件:" << args._schema << " " << args._vhost << " " << args._app << " "
			<< args._streamid << " " << args._param_strs
			<< "\r\n使用流量:" << totalBytes << " bytes,连接时长:" << totalDuration << "秒";

	});

	//监听播放失败(未找到特定的流)事件
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastStreamNoneReader, [](BroadcastStreamNoneReaderArgs) {
		bool flag = 1;
		weak_ptr<MediaSource> weakSrc = sender.shared_from_this();

		auto strongSrc = weakSrc.lock();
		if (!flag || !strongSrc) {
			return;
		}
		//strongSrc->close(true);
		int nMediaReEncode = (int)mINI::Instance()[ReEncode::mediaReEncode];

		if (sender.getApp() == "rtp_encode"|| sender.getApp() == "media_proxy_encode"|| sender.getApp() == "media_proxy")
		{
			//if (sender.getSchema() == RTMP_SCHEMA)
			{
				std::string sDstUrl = mINI::Instance()[ReEncode::sPushDstPrefix]; //"rtmp://127.0.0.1:1935/live/";
				sDstUrl += sender.getId();
				auto delayTask = EventPollerPool::Instance().getPoller()->doDelayTask(1000, [sDstUrl]() {
					DelFfmpegSource(sDstUrl);
					return 0;
				});

			}
			return;
		}
		else
		{
			strongSrc->close(true);
		}
	});

	}, nullptr);

	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastPlayBackFileOver, [](BroadcastPlayBackFileOverArgs)
	{

	}
	);
	NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastDownLoadFileOver, [](BroadcastDownLoadFileOverArgs)
	{

	}
	);
}
//使用nats通信时不需要JAVA回调
#define DEAL_HOOK_URL_EMPTY(url,hookKey,dealFunc)\
if(url.empty())\
{\
    if (GetTopicOfHookKey(hookKey).length())\
    {\
    }\
    else\
    {\
        dealFunc;\
        return ;\
    }\
}
void printCodeVersionInfo();
void RemoveInvalidSipInviteInfo(std::string sStreamID)
{

	lock_guard<recursive_mutex> lck(g_SipInviteInfoMapMutex);
	long long timeNow = time(NULL);
	std::map<std::string /*SSRC */, _tagSipInviteInfo*>::iterator iterBegin = g_SipInviteInfoMap.begin();
	std::map<std::string /*SSRC */, _tagSipInviteInfo*>::iterator iterEnd = g_SipInviteInfoMap.end();
	for (; iterBegin != iterEnd; )
	{
		_tagSipInviteInfo* pTemp = iterBegin->second;
		bool bAdd = true;
		if (pTemp)
		{
			if (pTemp->sApiHookStreamID == sStreamID)
			{
				iterBegin = g_SipInviteInfoMap.erase(iterBegin);
				delete pTemp;
				return;
			}
			if (!pTemp->m_bUsed)
			{
				int nTimeDiff = timeNow - pTemp->llLastUpdateTime;
				if (nTimeDiff > SSRC_RESPONSE_EXPIRE_SECONDE)
				{
					InfoL << " Timer work remove over time sipInviteInfo " << iterBegin->second->sApiHookStreamID.c_str() << " " << iterBegin->second->sSSRCACK_Hex.c_str();
					InfoL << " 收流超时 " << iterBegin->second->sChannelName;

					if (iterBegin->second->bRecordVideo)
					{
						//do hook
						NoticeCenter::Instance().emitEvent(Broadcast::kBroadcast_NoticeRecordVideoResult, iterBegin->second->sDeviceID,
							iterBegin->second->sChannelID, std::string(""), -1, std::string("recieve RTP data timeout!"), std::string(""), iterBegin->second->sCallId);
					}
					iterBegin = g_SipInviteInfoMap.erase(iterBegin);
					delete pTemp;
					bAdd = false;
				}
			}
			else
			{

			}
		}
		if (bAdd)
			iterBegin++;
	}
}
extern time_t g_lastHeatBeatTime;
#include "./NatsHook/NatsWrap.h"
void InitTimerWorkThr()
{
	EventPoller::Ptr ptr = EventPollerPool::Instance().getPoller();
	static 	std::shared_ptr<Timer> _timer = std::make_shared<Timer>(60.0f, []() {
		static int nTimes = 0;
		if ((nTimes++) % 30 == 0)
		{
			printCodeVersionInfo();
		}
		//if ((nTimes++) % 60 == 0)
		{
			RemoveInvalidSipInviteInfo("");
		}
		time_t timeNow = time(NULL);
		if (timeNow - g_lastHeatBeatTime > HEART_BEAT_EXPIRE_SECONDE)
		{
			std::string sRegValuie = GetNatsRegistJson().toStyledString();
			bool bPub = CNatsWrap::GetInstance()->PublishMessage(NATS_TOPIC_REGIST, (char*)sRegValuie.c_str());
			InfoL << "PublishMessage to Nats Server" << sRegValuie << "ret " << bPub;
		}
		return true;
	}, ptr);


}
void installWebHook() {
	GET_CONFIG(bool, hook_enable, Hook::kEnable);
	GET_CONFIG(string, hook_adminparams, Hook::kAdminParams);
	if (sMediaServerID.length() == 0)
	{
		GET_CONFIG(string, mediaServerId, General::kMediaServerId);

		mediaServerId = (std::string)mINI::Instance()[SvcRegConfig::kCluster_ip];//"10.129.91.40";
		mediaServerId += "_";
		mediaServerId += std::to_string((int)mINI::Instance()[SvcRegConfig::kPort]);
		sMediaServerID = mediaServerId;
	}
	InitTimerWorkThr();
	if (atoi(mINI::Instance()[PlayBack::kUseLocalHook].c_str()))
	{
		initLocalEventListener();
	}
	else
	{
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastMediaPublish, [](BroadcastMediaPublishArgs) {
			GET_CONFIG(string, hook_publish, Hook::kOnPublish);
			DEAL_HOOK_URL_EMPTY(hook_publish, Hook::kOnPublish, invoker("", ProtocolOption()););
			if (!hook_enable || args._param_strs == hook_adminparams || hook_publish.empty()) {
				invoker("", ProtocolOption());
				return;
			}
			//异步执行该hook api，防止阻塞NoticeCenter
			auto body = make_json(args);
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			body["originType"] = (int)type;
			body["originTypeStr"] = getOriginTypeString(type);

			//执行hook
			do_hook(hook_publish, body, [invoker](const Value& obj, const string& err) mutable {
				ProtocolOption option;
				if (err.empty()) {
					//推流鉴权成功
					if (obj.isMember("enable_hls")) {
						option.enable_hls = obj["enable_hls"].asBool();
					}
					if (obj.isMember("enable_mp4")) {
						option.enable_mp4 = obj["enable_mp4"].asBool();
					}

					//屏蔽SIP音量控制选项，直接开启音量
					//if (obj.isMember("enable_audio")) {
					//	option.enable_audio = obj["enable_audio"].asBool();
					//}
					option.enable_audio = true;
					InfoL << "disable sip audio control, set option.enable_audio true";

					if (obj.isMember("add_mute_audio")) {
						option.add_mute_audio = obj["add_mute_audio"].asBool();
					}
					if (obj.isMember("mp4_save_path")) {
						option.mp4_save_path = obj["mp4_save_path"].asString();
					}
					if (obj.isMember("mp4_max_second")) {
						option.mp4_max_second = obj["mp4_max_second"].asUInt();
					}
					if (obj.isMember("hls_save_path")) {
						option.hls_save_path = obj["hls_save_path"].asString();
					}
					if (obj.isMember("enable_rtsp")) {
						option.enable_rtsp = obj["enable_rtsp"].asBool();
					}
					if (obj.isMember("enable_rtmp")) {
						option.enable_rtmp = obj["enable_rtmp"].asBool();
					}
					if (obj.isMember("enable_ts")) {
						option.enable_ts = obj["enable_ts"].asBool();
					}
					if (obj.isMember("enable_fmp4")) {
						option.enable_fmp4 = obj["enable_fmp4"].asBool();
					}
					if (obj.isMember("continue_push_ms")) {
						option.continue_push_ms = obj["continue_push_ms"].asUInt();
						option.continue_push_ms = 0;
					}
					invoker(err, option);
				}
				else {
					//推流鉴权失败
					invoker(err, option);
				}

			}, Hook::kOnPublish);

			EventDetail detail;
			detail["stream"] = sender.getIdentifier();
			detail["resCode"] = "0";
			std::string message = "ip:" + sender.get_peer_ip()
				+ " port:" + to_string(sender.get_peer_port())
				+ " " + getOriginTypeString(type);
			detail["message"] = message;
			EventTrack::do_send_event("M0000", detail);
		});
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastMediaPlayed, [](BroadcastMediaPlayedArgs) {
			GET_CONFIG(string, hook_play, Hook::kOnPlay);
			DEAL_HOOK_URL_EMPTY(hook_play, Hook::kOnPlay, invoker(""));
			if (!hook_enable || args._param_strs == hook_adminparams || /*hook_play.empty() ||*/ sender.get_peer_ip() == "127.0.0.1") {
				invoker("");
				return;
			}
			CMediaTokenCheck tockenCheck;
			tockenCheck.SetMediaSessionTokenValue(args._sTokenValue);
			if (IsInWhiteList(sender.get_peer_ip()))
			{
				InfoL << "ip : " << sender.get_peer_ip() << " is in white list, no token check";
			}
			else if (!tockenCheck.ISValideToken() || tockenCheck.IsOverLimiteTime() || args._streamid.find(tockenCheck.GetMediaStreamID()) == -1)
			{
				if (args._schema != TS_SCHEMA && args._schema != HLS_SCHEMA)
				{
					InfoL << " onPlay token check Invalid for media tocken " << args._sTokenValue << " reqest streamid" << args._streamid << " streamid in token" <<
						tockenCheck.GetMediaStreamID() << " is InvalidToken" << tockenCheck.ISValideToken() << "Is overTime " << tockenCheck.IsOverLimiteTime();
					invoker("token check invalid for media");
					return;
				}
			}
			auto body = make_json(args);
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			//执行hook
			do_hook(hook_play, body, [invoker](const Value& obj, const string& err) {
				invoker(err);
			}, Hook::kOnPlay);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastFlowReport, [](BroadcastFlowReportArgs) {
			GET_CONFIG(string, hook_flowreport, Hook::kOnFlowReport);
			DEAL_HOOK_URL_EMPTY(hook_flowreport, Hook::kOnFlowReport, return);

			if (!hook_enable || args._param_strs == hook_adminparams || /*hook_flowreport.empty() ||*/ sender.get_peer_ip() == "127.0.0.1") {
				return;
			}
			auto body = make_json(args);
			body["totalBytes"] = (Json::UInt64)totalBytes;
			body["duration"] = (Json::UInt64)totalDuration;
			body["player"] = isPlayer;
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			//执行hook
			do_hook(hook_flowreport, body, nullptr, Hook::kOnFlowReport);
		});


		static const string unAuthedRealm = "unAuthedRealm";

		//监听kBroadcastOnGetRtspRealm事件决定rtsp链接是否需要鉴权(传统的rtsp鉴权方案)才能访问
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastOnGetRtspRealm, [](BroadcastOnGetRtspRealmArgs) {
			GET_CONFIG(string, hook_rtsp_realm, Hook::kOnRtspRealm);
			DEAL_HOOK_URL_EMPTY(hook_rtsp_realm, Hook::kOnRtspRealm, invoker(""));
			if (!hook_enable || args._param_strs == hook_adminparams || /* hook_rtsp_realm.empty() || */ sender.get_peer_ip() == "127.0.0.1") {
				//无需认证
				invoker("");
				return;
			}

			auto body = make_json(args);
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			//执行hook
			do_hook(hook_rtsp_realm, body, [invoker](const Value& obj, const string& err) {
				if (!err.empty()) {
					//如果接口访问失败，那么该rtsp流认证失败
					invoker(unAuthedRealm);
					return;
				}
				invoker(obj["realm"].asString());
			}, Hook::kOnRtspRealm);
		});

		//监听kBroadcastOnRtspAuth事件返回正确的rtsp鉴权用户密码
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastOnRtspAuth, [](BroadcastOnRtspAuthArgs) {
			GET_CONFIG(string, hook_rtsp_auth, Hook::kOnRtspAuth);
			DEAL_HOOK_URL_EMPTY(hook_rtsp_auth, Hook::kOnRtspAuth, invoker(false, makeRandStr(12)));
			if (unAuthedRealm == realm || !hook_enable /* || hook_rtsp_auth.empty() */) {
				//认证失败
				invoker(false, makeRandStr(12));
				return;
			}
			auto body = make_json(args);
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			body["user_name"] = user_name;
			body["must_no_encrypt"] = must_no_encrypt;
			body["realm"] = realm;
			//执行hook
			do_hook(hook_rtsp_auth, body, [invoker](const Value& obj, const string& err) {
				if (!err.empty()) {
					//认证失败
					invoker(false, makeRandStr(12));
					return;
				}
				invoker(obj["encrypted"].asBool(), obj["passwd"].asString());
			}, Hook::kOnRtspAuth);
		});


		//监听rtsp、rtmp源注册或注销事件
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastMediaChanged, [](BroadcastMediaChangedArgs) {
			GET_CONFIG(string, hook_stream_chaned, Hook::kOnStreamChanged);
			DEAL_HOOK_URL_EMPTY(hook_stream_chaned, Hook::kOnStreamChanged, return);
			if (!hook_enable || hook_stream_chaned.empty()) {
				return;
			}
			if (!bRegist)
			{
				if (sender.getApp() != "rtp")
				{
					std::string sHookID = sender.getId();
					InfoL << sender.getApp() << "  streamid " << sender.getId() << " hook id " << sHookID << " regist false will no hook";
					return;
				}
			}
			ArgsType body;
			if (bRegist) {
				body = makeMediaSourceJson(sender);
				body["regist"] = bRegist;
				body["stream"] = sender.getId();
			}
			else {
				body["schema"] = sender.getSchema();
				body[VHOST_KEY] = sender.getVhost();
				body["app"] = sender.getApp();
				body["stream"] = sender.getId();
				body["regist"] = bRegist;
				if (sender.getSchema() == RTMP_SCHEMA)
				{
					int nValue = 0;
					//TODO sender.GetProperty(PID_RECV_MEDIA_TIMEOUT, &nValue, sizeof(int));
					body["recv_timeout"] = nValue;

				}


			}
			if (sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID).length())
				body["callId"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);

			std::string sBody = body.toStyledString();
			//执行hook
			do_hook(hook_stream_chaned, body, nullptr, Hook::kOnStreamChanged);

			if (!bRegist)
			{
				EventDetail detail;
				detail["stream"] = sender.getId();
				detail["resCode"] = "0";
				std::string message = "schema:" + sender.getSchema() + " app:" + sender.getApp() + " unregist";
				detail["message"] = message;
				detail["callId"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
				detail["deviceId"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
				detail["channelId"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
				detail["deviceName"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_NAME);
				detail["inviteStream"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_SSRC_HEX);
				detail["playType"] = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_TYPE);

				if (sender.getSchema() == RTMP_SCHEMA)
				{
					EventTrack::do_send_event("M0200", detail);
				}
				else
				{
					EventTrack::do_send_event("", detail);
				}
			}
			else
			{
				EventDetail detail;
				detail["stream"] = sender.getId();
				detail["resCode"] = "0";
				std::string message = "schema:" + sender.getSchema() + " app:" + sender.getApp() + " regist";
				detail["message"] = message;
				std::string sEventID;
				if (sender.getSchema() == RTMP_SCHEMA)
				{
					EventTrack::do_send_event("M0101", detail);

					// 流首次生成后，上报流信息
					MediaInfo info;
					info._schema = sender.getSchema();
					info._vhost = sender.getVhost();
					info._app = sender.getApp();
					info._streamid = sender.getId();
					NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastStreamInfoReport, info);
				}
				else
				{
					EventTrack::do_send_event("", detail);
				}

			}
			if (bRegist)
			{
				if (sender.getApp() == "rtp" && sender.getSchema() == RTMP_SCHEMA)
				{
					if (sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID).length())
						GrabAndUploadPic(sender);
				}
				if (sender.getApp() == "rtp" && sender.getSchema() == RTSP_SCHEMA)
				{
					if (sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID).length())
					{

						bool bEncode = sender.GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_ENCODE);
						bool bRecordUpLoad = sender.GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_STREAM_BE_RECORD_MP4);

						InfoL << "will add ffmpeg source bEncode" << bEncode << " " << sender.getId();
#ifdef _MSC_VER
						bEncode = 1;
#endif



						if (bEncode)
						{
							AddEncodeStreamOfStreamID(APP_RTP_ENCODE_STR,sender.getId(), sender.getId());//自动添加压缩流

						}
						if (bRecordUpLoad)//开启文件上传
						{
							std::string sCallId = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
							std::string sChannelID = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
							std::string sDeviceID = sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
							std::string sStreamID = sender.getId();
							GET_CONFIG(string, video_transfer_url, VideoTransferCfg::kVideoTransferUrl);//文件上传后hook地址
							GET_CONFIG(int, video_transfer_has_gpu, VideoTransferCfg::kVideoTransferHasGPU);// 
							if (video_transfer_url.length() && video_transfer_has_gpu)//如果拥有GPU则能保证效率 否则CPU转码不能保证效率
								CallAIAlarmVidroRecordUpLoad(sStreamID, sChannelID, sDeviceID, sCallId);
						}
					}
				}
			}
			else
			{
				bool bRemoveHoolInfo = false;
				if (sender.getApp() == "rtp" && sender.getSchema() == RTSP_SCHEMA)
				{
					if (sender.GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID).length())
					{
						std::string sHookID = sender.getId();
						std::string sDstUrl = GetEncodePushDstPrifix(APP_RTP_ENCODE_STR) + sHookID; //"rtmp://127.0.0.1:1935/live/";
						auto delayTask = EventPollerPool::Instance().getPoller()->doDelayTask(500, [sDstUrl]() {
							InfoL << "call Del FFmpeg source by rtp media release  " << sDstUrl;
							DelFfmpegSource(sDstUrl);
							return 0;
						});
					}
				}

			}
		});

		GET_CONFIG_FUNC(vector<string>, origin_urls, Cluster::kOriginUrl, [](const string& str) {
			vector<string> ret;
			for (auto& url : split(str, ";")) {
				trim(url);
				if (!url.empty()) {
					ret.emplace_back(url);
				}
			}
			return ret;
		});

		//监听播放失败(未找到特定的流)事件
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastNotFoundStream, [](BroadcastNotFoundStreamArgs) {
			if (!origin_urls.empty())
			{
				//设置了源站，那么尝试溯源
				static atomic<uint8_t> s_index{ 0 };
				pullStreamFromOrigin(origin_urls, s_index.load(), 0, args, closePlayer);
				++s_index;
				return;
			}

			if (start_with(args._param_strs, kEdgeServerParam))
			{
				//源站收到来自边沿站的溯源请求，流不存在时立即返回拉流失败
				closePlayer();
				return;
			}
			if (args._schema == TS_SCHEMA)
			{
				return;
			}
			//记录某一路流未找到次数  如果连续多次未找到
#if 1

			GET_CONFIG(string, hook_stream_not_found, Hook::kOnStreamNotFound);
#ifndef _DEBUG
			DEAL_HOOK_URL_EMPTY(hook_stream_not_found, Hook::kOnStreamNotFound, return);
			if (!hook_enable /* || hook_stream_not_found.empty() */) {
				//如果确定这个流不存在，可以closePlayer()返回播放器流不存在
				//closePlayer();
				return;
			}
#endif
			auto body = make_json(args);
			std::string sReqStreamID = body["stream"].asString();
			std::string sRealStreamID = sReqStreamID;

			std::string sReqApp = body["app"].asString();
			InfoL << "stream not found  streamid app" << sReqStreamID.c_str() << " " << sReqApp.c_str();
			 
				
			if (sReqApp == APP_RTP_ENCODE_STR || sReqApp == APP_MEDIA_PROXY_ENCODE_STR)
			{
				sRealStreamID = GetOriginStreamIdByEncodeStreamId(sRealStreamID);//这里可能是带分辨率的流ID
			}
			if ((sReqApp == APP_RTP_ENCODE_STR || sReqApp == APP_MEDIA_PROXY_ENCODE_STR) && sRealStreamID.length())
			{
				bool bAddEncode = false;
				std::string sSrcUrl = GetEncodePushSrcPrifix(sReqApp) + sRealStreamID;// "rtsp://127.0.0.1:554/rtp/";
				std::string sDstUrl = GetEncodePushDstPrifix(sReqApp) + body["stream"].asString(); //"rtmp://127.0.0.1:1935/live/";

				if (sReqApp == APP_RTP_ENCODE_STR)
				{
						RtpProcess::Ptr rtpProcessPtr = RtpSelector::Instance().getProcess(sRealStreamID, false);
						if (rtpProcessPtr)
						{
							AddEncodeStreamOfStreamID(sReqApp,sRealStreamID, sReqStreamID);//自动添加压缩流
							return;
						}
				}
				if (sReqApp == APP_MEDIA_PROXY_ENCODE_STR)
				{
					auto src = MediaSource::find("", "media_proxy", sRealStreamID);
					if (src)
					{
						AddEncodeStreamOfStreamID(sReqApp, sRealStreamID, sReqStreamID);//自动添加压缩流
						return;
					}
				}
			}
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			//执行hook
			if (1)
			{
				std::string sReqStreamID = body["stream"].asString();
				lock_guard<recursive_mutex> lck(g_NotFoundHookedTimeMutex);
				long long  timeNow = (unsigned)time(NULL);// getCurrentMillisecond(true) / 1000;
				if (timeNow > 0)
				{
					if (s_NotFoundHookedTime.find(sReqStreamID) == s_NotFoundHookedTime.end())
					{
						s_NotFoundHookedTime[sReqStreamID] = timeNow;
					}
					else
					{
						long long  ulHookValue = s_NotFoundHookedTime[sReqStreamID];
						if (timeNow - ulHookValue < 10)
						{
							InfoL << "stream not found hook too quick will return time diff " << sReqStreamID.c_str() << (timeNow - ulHookValue);
							return;
						}
						s_NotFoundHookedTime[sReqStreamID] = timeNow;
					}
				}

			}
			do_hook(hook_stream_not_found, body, nullptr, Hook::kOnStreamNotFound);
#else
			closePlayer();
#endif
		});

		static auto getRecordInfo = [](const RecordInfo& info) {
			ArgsType body;
			body["start_time"] = (Json::UInt64)info.start_time;
			body["file_size"] = (Json::UInt64)info.file_size;
			body["time_len"] = info.time_len;
			body["file_path"] = info.file_path;
			body["file_name"] = info.file_name;
			body["folder"] = info.folder;
			body["url"] = info.url;
			body["app"] = info.app;
			body["stream"] = info.stream;
			body[VHOST_KEY] = info.vhost;
			return body;
		};

#ifdef ENABLE_MP4
		//录制mp4文件成功后广播
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastRecordMP4, [](BroadcastRecordMP4Args) {
			GET_CONFIG(string, hook_record_mp4, Hook::kOnRecordMp4);

			//发送到FTP服务，由转码服务转码上传
			InfoL << "emit kBroadcastRecordMP4 event, record " << info.file_path << " over";
			InfoL << "record mp4 sip call ID" << info.recodrInfoAppLayerData.sCallId << " reason " << info.recodrInfoAppLayerData.eRecrodReason;
			if (info.recodrInfoAppLayerData.sCallId.length( ))
			{
				if (info.recodrInfoAppLayerData.eRecrodReason == E_MEDIA_RECORD_REASON_YANGGUANG_CAIGOU|| info.recodrInfoAppLayerData.eRecrodReason == E_MEDIA_RECORD_REASON_AI_ALARM)
				{
					 
							UpLoadRecordFile(info.file_path, info);
					 
				}
			}

			DEAL_HOOK_URL_EMPTY(hook_record_mp4, Hook::kOnRecordMp4, return);

			if (!hook_enable /* || hook_record_mp4.empty() */) {
				return;

			}
			//执行hook
			ArgsType body = getRecordInfo(info);
			do_hook(hook_record_mp4, body, nullptr, Hook::kOnRecordMp4);
		});
#endif //ENABLE_MP4

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastRecordTs, [](BroadcastRecordTsArgs) {
			GET_CONFIG(string, hook_record_ts, Hook::kOnRecordTs);

			DEAL_HOOK_URL_EMPTY(hook_record_ts, Hook::kOnRecordTs, return);
			if (!hook_enable /* || hook_record_ts.empty() */) {
				return;
			}
			// 执行 hook
			ArgsType body = getRecordInfo(info);
			do_hook(hook_record_ts, body, nullptr, Hook::kOnRecordTs);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastShellLogin, [](BroadcastShellLoginArgs) {
			GET_CONFIG(string, hook_shell_login, Hook::kOnShellLogin);

			DEAL_HOOK_URL_EMPTY(hook_shell_login, Hook::kOnShellLogin, invoker(""));
			if (!hook_enable /* || hook_shell_login.empty() */ || sender.get_peer_ip() == "127.0.0.1") {
				invoker("");
				return;
			}
			ArgsType body;
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			body["user_name"] = user_name;
			body["passwd"] = passwd;

			//执行hook
			do_hook(hook_shell_login, body, [invoker](const Value&, const string& err) {
				invoker(err);
			}, Hook::kOnShellLogin);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastStreamNoneReader, [](BroadcastStreamNoneReaderArgs) {
			GET_CONFIG(string, hook_stream_none_reader, Hook::kOnStreamNoneReader);

			DEAL_HOOK_URL_EMPTY(hook_stream_none_reader, Hook::kOnStreamNoneReader, return);
			if (!hook_enable /* || hook_stream_none_reader.empty() */) {
				return;
			}
			std::string sStreamID = sender.getId();
			if (sStreamID.find("00000000_0000") != -1)//如果是特殊的推流源
			{
				InfoL << "find streamid with 00000000_0000 will no hook";
				return;
			}


			if (!origin_urls.empty()) {
				//边沿站无人观看时立即停止溯源
				sender.close(false);
				WarnL << "无人观看主动关闭流:" << sender.getOriginUrl();
				return;
			}
			if (sender.getApp() == "rtp_encode" || sender.getApp() == "media_proxy_encode" || sender.getApp() == "media_proxy")
			{

				std::string sDstUrl = GetEncodePushDstPrifix(sender.getApp()) + sender.getId(); //"rtmp://127.0.0.1:1935/live/";
				InfoL << "call Del FFmpeg source " << sDstUrl;
				DelFfmpegSource(sDstUrl);
				return;
			}
			if (sender.GetAppLayerDataHelper())
			{
				//TODO  如果是对讲流 则不关闭 sender.GetAppLayerDataHelper()
			}
			weak_ptr<MediaSource> weakSrc = sender.shared_from_this();
			std::string sApp = sender.getApp();
			ArgsType body;
			body["schema"] = sender.getSchema();
			body[VHOST_KEY] = sender.getVhost();
			body["app"] = sApp;
			body["stream"] = sender.getId();
			if (sender.GetAppLayerDataHelper())
				body["callId"] = sender.GetAppLayerDataHelper()->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
			InfoL << "recv  kBroadcastStreamNoneReader app " << sender.getApp() << " schema  " << sender.getSchema() << " stream " << sender.getId();
			EventDetail detail;
			detail["stream"] = sender.getId();
			detail["resCode"] = "0";
			std::string message = "schema:" + sender.getSchema() + " app:" + sender.getApp() + " StreamNoneReader";
			detail["message"] = message;
			if (sender.getSchema() == RTMP_SCHEMA)
			{
				EventTrack::do_send_event("M0201", detail);
			}
			else
			{
				EventTrack::do_send_event("", detail);
			}


			//执行hook
			do_hook(hook_stream_none_reader, body, [weakSrc](const Value& obj, const string& err)
			{
				bool flag = obj["close"].asBool();
				auto strongSrc = weakSrc.lock();
				if (!flag || !err.empty() || !strongSrc)
				{
					return;
				}
				strongSrc->close(false);
				WarnL << "无人观看主动关闭流:" << strongSrc->getOriginUrl();
			}, Hook::kOnStreamNoneReader);
		});

		/**
		 * kBroadcastHttpAccess事件触发机制
		 * 1、根据http请求头查找cookie，找到进入步骤3
		 * 2、根据http url参数查找cookie，如果还是未找到cookie则进入步骤5
		 * 3、cookie标记是否有权限访问文件，如果有权限，直接返回文件
		 * 4、cookie中记录的url参数是否跟本次url参数一致，如果一致直接返回客户端错误码
		 * 5、触发kBroadcastHttpAccess事件
		 */
		 //开发者应该通过该事件判定http客户端是否有权限访问http服务器上的特定文件
		 //CMICT_MediaKit会记录本次鉴权的结果至cookie
		 //如果鉴权成功，在cookie有效期内，那么下次客户端再访问授权目录时，CMICT_MediaKit会直接返回文件
		 //如果鉴权失败，在cookie有效期内，如果http url参数不变(否则会立即再次触发鉴权事件)，CMICT_MediaKit会直接返回错误码
		 //如果用户客户端不支持cookie，那么CMICT_MediaKit会根据url参数查找cookie并追踪用户，
		 //如果没有url参数，客户端又不支持cookie，那么会根据ip和端口追踪用户
		 //追踪用户的目的是为了缓存上次鉴权结果，减少鉴权次数，提高性能
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastHttpAccess, [](BroadcastHttpAccessArgs) {
			GET_CONFIG(string, hook_http_access, Hook::kOnHttpAccess);
			if (sender.get_peer_ip() == "127.0.0.1" || parser.Params() == hook_adminparams) {
				//如果是本机或超级管理员访问，那么不做访问鉴权；权限有效期1个小时
				invoker("", "", 60 * 60);
				return;
			}
			DEAL_HOOK_URL_EMPTY(hook_http_access, Hook::kOnHttpAccess, invoker("", "", 0));
			if (!hook_enable /* || hook_http_access.empty() */) {
				//未开启http文件访问鉴权，那么允许访问，但是每次访问都要鉴权；
				//因为后续随时都可能开启鉴权(重载配置文件后可能重新开启鉴权)
				invoker("", "", 0);
				return;
			}

			ArgsType body;
			body["ip"] = sender.get_peer_ip();
			body["port"] = sender.get_peer_port();
			body["id"] = sender.getIdentifier();
			body["path"] = path;
			body["is_dir"] = is_dir;
			body["params"] = parser.Params();
			for (auto& pr : parser.getHeader()) {
				body[string("header.") + pr.first] = pr.second;
			}
			//执行hook
			do_hook(hook_http_access, body, [invoker](const Value& obj, const string& err) {
				if (!err.empty()) {
					//如果接口访问失败，那么仅限本次没有访问http服务器的权限
					invoker(err, "", 0);
					return;
				}
				//err参数代表不能访问的原因，空则代表可以访问
				//path参数是该客户端能访问或被禁止的顶端目录，如果path为空字符串，则表述为当前目录
				//second参数规定该cookie超时时间，如果second为0，本次鉴权结果不缓存
				invoker(obj["err"].asString(), obj["path"].asString(), obj["second"].asInt());
			}, Hook::kOnHttpAccess);
		});
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastPlayBackFileOver, [](BroadcastPlayBackFileOverArgs)
		{
			ArgsType body;
			body["origin_stream"] = sStreamID;
			body["stream"] = sStreamID;
			std::string sBody = body.toStyledString();
			return;
			//执行hook
			do_hook("", body, nullptr, Hook::kPlayBackFileOver);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastDownLoadFileOver, [](BroadcastDownLoadFileOverArgs)
		{
			ArgsType body;
			body["origin_stream"] = sStreamID;
			body["stream"] = sStreamID;
			std::string sBody = body.toStyledString();
			return;
			//执行hook
			do_hook("", body, nullptr, Hook::kDownLoadFileOver);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastRtpLostRate, [](BroadcastRtpLostRateArgs) {
			std::string streamId = args._streamid;
			char szRate[64];
			sprintf(szRate, "%.5f", rtpLossRate);
			std::string sLostRate = szRate;
			std::string msg = "rtp loss rate: " + sLostRate + ", streamid " + streamId;
			EventDetail detail;
			detail["stream"] = streamId;
			detail["resCode"] = "-1";
			detail["message"] = msg;
			EventTrack::do_send_event("M0204", detail);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastPSDecoderFail, [](BroadcastPSDecoderFailArgs) {

			std::string msg = reason;
			EventDetail detail;
			detail["stream"] = streamId;
			detail["resCode"] = "-1";
			detail["message"] = msg;
			EventTrack::do_send_event("M0203", detail);

		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastNoAvailablePort, [](BroadcastNoAvailablePortArgs) {

			std::string msg = "no available port.";
			EventDetail detail;
			detail["resCode"] = "-1";
			detail["message"] = msg;
			EventTrack::do_send_event("M0400", detail);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcast_RtpSendError, [](Broadcast_RtpSendErrorArgs) {

			ArgsType body;
			body["stream"] = (sStreamID);

			body["dst_url"] = args.dst_url;
			body["dst_port"] = args.dst_port;
			body["is_udp"] = args.is_udp;
			body["ssrc"] = args.ssrc;
			body["message"] = sErrorInfo;
			body["reason"] = ex.what();

			//body["callid"] = GetCallIdByStreamID(sStreamID);
			//执行hook
			return;
			do_hook("", body, [=](const Json::Value& allArgs, const std::string&)
			{
				auto src = MediaSource::find("", "rtp", sStreamID);
				if (!src)
				{
					throw ApiRetException("can not find the stream", API::NotFound);
				}

				src->getOwnerPoller()->async([=]() mutable
				{
					// ssrc如果为空，关闭全部
					if (!src->stopSendRtp(body["ssrc"].asString()))
					{

						return;
					}

				});
			},
				Hook::kRtpSendError);

		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcast_NoticeRecordVideoResult, [](BroadcastRecordVideo) {
			GET_CONFIG(string, hook_recordresult, Hook::kOnRecordResult);
			DEAL_HOOK_URL_EMPTY(hook_recordresult, Hook::kOnRecordResult, return);
			if (!hook_enable) {
				return;
			}
			ArgsType body;
			std::string tempCall_id;
			if (call_id.length() == 0)
			{
				if (stream_id.length())
				{
					//TODO  tempCall_id = GetCallIdByStreamID(stream_id);
				}
				else
				{
					tempCall_id = "-9999";
					WarnL << "call_id and stream both null, can't find tempCall_id ";
				}
			}
			else
				tempCall_id = call_id;

			body["callId"] = tempCall_id;
			body["deviceId"] = device_id;
			body["channelId"] = channel_id;
			//body["stream_id"] = stream_id;
			body["code"] = error_code;
			body["msg"] = msg;
			body["url"] = url;

			std::string strbody = body.toStyledString();
			InfoL << "do hook on_record_result: " << hook_recordresult << "body:" << strbody;
			//执行hook
			do_hook(hook_recordresult, body, [](const Value& obj, const string& err) {
				std::string msg = obj.toStyledString();
				InfoL << "on_record_result hook reply:" << msg << "err:" << err;
			}, Hook::kOnRecordResult);

		});

	 
		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcast_TransVideoCode, [](BroadcastTransVideoCode) {
			GET_CONFIG(string, hook_tans_video_code, Hook::kOnTransVideoCode);
			DEAL_HOOK_URL_EMPTY(hook_tans_video_code, Hook::kOnTransVideoCode, return);

			if (!hook_enable) {
				return;
			}

			GET_CONFIG(string, hook_fileserver, Hook::kOnFileServer);
			GET_CONFIG(string, hook_recordresult, Hook::kOnRecordResult);
			std::string device_id, channel_id, call_id;
			device_id = info.recodrInfoAppLayerData.sDeviceID;
			channel_id = info.recodrInfoAppLayerData.sChannelID;
			call_id = info.recodrInfoAppLayerData.sCallId;


			InfoL << "stream:" << info.stream << ", device_id:" << device_id << ", channel_id" << ", call_id" << call_id;

			ArgsType body, ftp_info;
			body["file_type"] = 3;
			ftp_info["ip"] = ftp_server_info.ftp_server_ip;
			ftp_info["port"] = atoi(ftp_server_info.ftp_server_port.c_str());
			ftp_info["user_name"] = ftp_server_info.ftp_server_user;
			ftp_info["user_pass"] = ftp_server_info.ftp_server_password;
			ftp_info["file_url"] = ftp_server_info.ftp_server_file_path;
			ftp_info["del_file_after_down_load"] = 1;
			body["ftp_info"] = ftp_info;
			body["channel_id"] = channel_id;
			body["dev_id"] = device_id;
			body["call_id"] = call_id;
			body["file_server_url"] = hook_fileserver;
			GET_CONFIG(int, interface_type, SvcRegConfig::kFileServerInterfaceType);
			body["file_server_type"] = interface_type;// FileServerInterfaceType 

			body["hook_result_url"] = hook_recordresult;

			std::string strbody = body.toStyledString();
			InfoL << "do hook on_trans_videocode: " << hook_tans_video_code << "body:" << strbody;

			do_hook(hook_tans_video_code, body, [](const Value& obj, const string& err) {
				std::string msg = obj.toStyledString();
				InfoL << "on_trans_videocode hook reply:" << msg << "err:" << err;
			}, Hook::kOnRecordResult);

			//RemoveStreamHookServerInfo(info.stream, true);
			//DeleteLocalFile(info.file_path);
		});

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcast_ConsumeSipInviteInfo, [](Broadcast_ConsumeSipInviteInfo)
		{
			//根据SSRC 得到呼叫 sendSSrcTime时间戳

			sipInviteInfo = ConsumeSipInviteInfoByRtpSSRC(ssrc, true);
			InfoL << "消费 SipInviteInfoByRtpSSRC :" << ssrc << ",ret :" << sipInviteInfo.sApiHookStreamID << " callid " << sipInviteInfo.sCallId;


			//closeRtpServer(sStreamID);
		}
		);

		NoticeCenter::Instance().addListener(nullptr, Broadcast::kBroadcastStreamInfoReport, [](BroadcastStreamInfoReport)
		{
			GET_CONFIG(string, hook_streaminfo_report, Hook::kOnStreamInfoReport);
			DEAL_HOOK_URL_EMPTY(hook_streaminfo_report, Hook::kOnStreamInfoReport, return);

			if (!hook_enable) {
				return;
			}

			uint32_t uRtpDelay = 0;
			uint32_t uDisplayDelay = 0;
			float fLostRate = 0.0F;
			float fErrorSeqRate = 0.0F;
			float fRtpSpeed = 0;
			uint32_t uStandardStream = 1;			// 码流是否规范
			uint32_t uGB28181Stream = 1;			// 是否为国标码流
			int iWidth = 0;
			int iHeight = 0;
			std::string sCodecType;
			std::string sMuxType = "RTP";
			std::string sDeviceId, sChannelId, sCallId;
			std::shared_ptr< IAppLayerDataHelper> pAppLayerDataHelper = nullptr;

			// 获取RTP包信息
			RtpProcess::Ptr pRtpProcess = RtpSelector::Instance().getProcess(info._streamid, false);
			if (pRtpProcess)
			{
				pAppLayerDataHelper = pRtpProcess->GetAppLayerDataHelper();

				auto p28181Process = pRtpProcess->GetProcess();
				if (p28181Process)
				{
					fLostRate = p28181Process->getLostRate();
					fErrorSeqRate = p28181Process->getErrorSeqRate();
					fRtpSpeed = p28181Process->getSpeed();
				}
			}

			// 获取解码后信息
			auto src = MediaSource::find(RTMP_SCHEMA, info._vhost, info._app, info._streamid);
			if (src)
			{
				if(!pAppLayerDataHelper)
					pAppLayerDataHelper = src->GetAppLayerDataHelper();

				for (auto& track : src->getTracks(false))
				{
					auto codec_type = track->getTrackType();
					if(codec_type != TrackVideo)
						continue;

					sCodecType = track->getCodecName();
					auto video_track = dynamic_pointer_cast<VideoTrack>(track);
					iWidth = video_track->getVideoWidth();
					iHeight = video_track->getVideoHeight();
					break;
				}
			}
			if (pAppLayerDataHelper)
			{
				uint64_t llInviteTimeMs = pAppLayerDataHelper->GetPropertyValueAsInt(APPLAYER_DATA_PID_SIPINVITE_INFO_INVITE_TIME_MS);
				if (pRtpProcess){
					uRtpDelay = pRtpProcess->GetRecRtpTime() - llInviteTimeMs;
				}
				if (src) {
					uDisplayDelay = src->GetGenStreamTime() - llInviteTimeMs;
				}
				sDeviceId = pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_DEV_ID);
				sChannelId = pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CHANNEL_ID);
				sCallId = pAppLayerDataHelper->GetPropertyValueAsString(APPLAYER_DATA_PID_SIPINVITE_INFO_CALL_ID);
			}

			// HOOK
			ArgsType body;
			body["deviceId"] = sDeviceId;
			body["channelId"] = sChannelId;
			body["callId"] = sCallId;
			body["streamId"] = info._streamid;
			body["rtpDelay"] = uRtpDelay;
			body["displayDelay"] = uDisplayDelay;
			body["rtpLostRate"] = fLostRate;
			body["rtpErrorSeqRate"] = fErrorSeqRate;
			body["rtpSpeed"] = fRtpSpeed;
			body["standardStream"] = uStandardStream;
			body["gb28181Stream"] = uGB28181Stream;
			body["videoWidth"] = iWidth;
			body["videoHeight"] = iHeight;
			body["videoCodecType"] = sCodecType;
			body["muxType"] = sMuxType;
			do_hook(hook_streaminfo_report, body, [](const Value& obj, const string& err) {
				std::string msg = obj.toStyledString();
				InfoL << Hook::kOnStreamInfoReport << " hook reply:" << msg << "err:" << err;
			}, Hook::kOnStreamInfoReport);
		}
		);

		reportServerStarted();
	};
	//定时上报保活
	reportServerKeepalive();

}
void unInstallWebHook() {
	g_keepalive_timer.reset();
}
