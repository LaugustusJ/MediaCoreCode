#include "SendFileToFileServerMgr.h"
#include "Http/HttpClientSendBinary.h"
#include "Util/TimeTicker.h"
#include "Util/NoticeCenter.h"
#include "Util/logger.h"
#include "jsoncpp/json.h"
#include "Common/config.h"
#include "curl/curl.h"

using toolkit::NoticeCenter;
using mediakit::HttpClientSendBinary;
using toolkit::Ticker;
using toolkit::SockException;
using mediakit::Parser;
using namespace mediakit;

void SendFileToFileServerMgr::AysnUploadFileToFileServer(UploadFileInfo info, UpLoadCallBackFunc call_back)
{
	InfoL << "upload " << info.local_file_path << " to " << info.file_server_url << " task start, stream_id:" << info.stream_id << ", waite_time:" << info.waite_time << " , FileServerInterfaceType:" << info.post_type;
	if (info.post_type == FileServerInterfaceType::E_BUSINESS_GROUP_INTERFACE)
	{
		SendFileToFileServerMgr mgr(info, call_back);
		mgr.UpLoadFileUseBusinessInterFace();
	}
	else
	{
		SendFileToFileServerMgr* p_mgr = new SendFileToFileServerMgr(info, call_back);
		pthread_t upload_thread;
		int res = pthread_create(&upload_thread, NULL, SendFileToFileServerMgr::UploadFileThread, (void*)p_mgr);
		if (res != 0)
		{
			InfoL << "AysnUploadVideoToFileServer create pthread failed, stop upload task.";
		}
		pthread_detach(upload_thread);
	}
}

void SendFileToFileServerMgr::SetUploadInfo(UploadFileInfo info)
{
	_info.local_file_name = info.local_file_name;
	_info.local_file_path = info.local_file_path;
	_info.stream_id = info.stream_id;
	_info.file_server_url = info.file_server_url;
	_info.waite_time = info.waite_time;
	_info.post_type = info.post_type;
	if (_info.local_file_name.length() == 0)
	{
		int pos = _info.local_file_path.find_last_of("/");
		if (pos == std::string::npos)
			pos = _info.local_file_path.find_last_of("\\");
		if (pos == std::string::npos)
			_info.local_file_name = _info.local_file_path;
		else
		{
			_info.local_file_name = _info.local_file_path.substr(pos + 1);
		}
	}
}

void* SendFileToFileServerMgr::UploadFileThread(void* pThis)
{
	SendFileToFileServerMgr* p_mgr = (SendFileToFileServerMgr*)pThis;
	if (p_mgr)
	{
		p_mgr->UpLoadFileUseAIInterFace();
		delete p_mgr;
		p_mgr = NULL;
	}
	else
		InfoL << "UseLibcurlUploadThread get SendFileToFileServerMgr null ptr";

	pthread_exit(NULL);
	return(NULL);
}

void SendFileToFileServerMgr::UpLoadFileUseAIInterFace()
{
	CURL* curl;
	CURLcode ret;
	curl = curl_easy_init();
	struct curl_httppost* post = NULL;
	struct curl_httppost* last = NULL;
	std::string response;

	std::string error_msg, file_server_reply_url;

	int error_code = 0;

	if (curl)
	{
		curl_easy_setopt(curl, CURLOPT_URL, (char*)_info.file_server_url.c_str());           //指定url

		curl_formadd(&post, &last, CURLFORM_PTRNAME, "file", CURLFORM_FILE, _info.local_file_path.c_str(), CURLFORM_FILENAME, _info.local_file_name.c_str(), CURLFORM_END);

		curl_easy_setopt(curl, CURLOPT_HTTPPOST, post);                     //构造post参数   
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, file_server_reply_cb);          //绑定相应
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)&response);        //绑定响应内容的地址

		ret = curl_easy_perform(curl);                          //执行请求

		if (ret == 0)
		{
			curl_easy_cleanup(curl);
			Json::Value jsonRoot;
			Json::Reader jsonParser;
			//解析json
			if (jsonParser.parse(response, jsonRoot))
			{
				//获取json中错误码
				if (jsonRoot.isMember("code"))
				{
					int temp_code = jsonRoot["code"].asInt();
					//检查错误码
					if (temp_code == 200)
					{
						//获取URL
						if (jsonRoot.isMember("data"))
						{
							error_code = 0;
							file_server_reply_url = jsonRoot["data"].asString();
						}
						else
						{
							error_code = -1;
							error_msg = std::string("there is no data key in file server reply , reply info:") + response;
						}//获取URL
					}
					else
					{
						error_code = -1;
						error_msg = std::string("file server reply error code, reply info:") + response;
					}//检查错误码
				}
				else
				{
					error_code = -1;
					error_msg = std::string("there is no code key in file server reply , reply info:") + response;
				}//获取json中错误码
			}
			else
			{
				error_code = -1;
				error_msg = std::string("parse file server reply to json fail, reply info:") + response;
			}//解析json
		}
		else
		{
			error_code = -1;
			std::ostringstream buffer;
			buffer << "curl_easy_perform reply error code:" << ret << ", " << curl_easy_strerror(ret);
			error_msg = buffer.str();
		}
	}
	else
	{
		error_code = -1;
		error_msg = "AysnUploadVideoToFileServer create pthread failed, stop upload task.";
		//InfoL << error_msg;
	}
	string sLogMsg = error_msg;
#ifdef WIN32   //windows下需要转码
	sLogMsg =	strCoding::UTF8ToGB2312(error_msg);
#endif	 
	InfoL << "upload " << _info.local_file_path << " to " << _info.file_server_url << " task end, device_id:" << _info.device_id << ", channel_id:" << _info.channel_id
		<< ", stream_id:" << _info.stream_id << ", error_code : " << error_code << ", error_msg : " << sLogMsg << ", FileServerInterfaceType:" << _info.post_type;


	if (_call_back)
		_call_back(file_server_reply_url, error_code, error_msg);
	else
		InfoL << "SendFileToFileServerMgr call_back is NULL, will not hook result to java";
}

void  SendFileToFileServerMgr::UpLoadFileUseBusinessInterFace()
{
	//异步执行上传，需取出变量
	UploadFileInfo info = _info;
	//std::string sFilePath = _info.local_file_path;
	//std::string sFileServerUrl = _info.file_server_url;
	//std::string sMediaID = _info.stream_id;
	//int nTimeoutSec = _info.waite_time;
	//FileServerInterfaceType post_type = _info.post_type;
	UpLoadCallBackFunc call_back = _call_back;

	//std::string device_id, channel_id, api_hook_stream_id, call_id;

#ifdef WIN32
	if (info.file_server_url.length() == 0)
		info.file_server_url = "http://192.168.106.10:8888/onecity/bc/file/rpc/fileOperation/chunkUploadFile";
#endif
	if (info.file_server_url.empty())
		return;
	//if (sHookKey.empty())
	//	return;
	if (info.local_file_path.empty())
		return;

	HttpClientSendBinary::Ptr requester = std::make_shared<HttpClientSendBinary>();
	requester->setMethod("POST");
	requester->setBinaryFileName(info.local_file_path.c_str());

	std::shared_ptr<Ticker> pTicker(new Ticker);
	requester->startRequester(info.file_server_url, [/*sFileServerUrl, api_hook_stream_id, call_id, device_id, channel_id,*/ pTicker, requester, info,/*sFilePath, sMediaID, post_type, */call_back]
	                                           (const SockException &ex, const Parser &res) mutable
	{
		std::string sErrorValue = res.Content();
		int nUploadResuletCode = 0;
		std::string sUpLoadResultMsg, sUpLoadResultUrl;
		if (res.Content().length())
		{
			if (ex)
			{
				nUploadResuletCode = -1;
				sUpLoadResultMsg = std::string("fail result ") + ex.what();
			}
			else
			{
				Json::Value jsonRoot;
				Json::Reader jsonParser;
				bool ret = jsonParser.parse(sErrorValue, jsonRoot);
				if (ret)
				{
					if (jsonRoot.isMember("body") && jsonRoot["body"].isMember("url"))
					{
						sUpLoadResultUrl = jsonRoot["body"]["url"].asString();
						nUploadResuletCode = 0;
						//sUpLoadResultMsg = "SUCC";
						sUpLoadResultMsg = "";
					}
					else
					{
						nUploadResuletCode = -1;
						std::string reply_info = jsonRoot.toStyledString();
						sUpLoadResultMsg = std::string("get body and url from json fail, reply info: ") + reply_info;
					}
				}
				else
				{
					nUploadResuletCode = -1;
					std::string reply_info = jsonRoot.toStyledString();
					sUpLoadResultMsg = std::string("parse to json fail, reply info: ") + reply_info;
				}
			}
		}
		else
		{
			nUploadResuletCode = -1;
			sUpLoadResultMsg = ex.what();
		}
		string sLog = sUpLoadResultMsg;
#ifdef WIN32   //windows下需要转码
		sLog = strCoding::UTF8ToGB2312(sUpLoadResultMsg);
#endif	
 
		InfoL << "upload " << info.local_file_path << " to " << info.file_server_url << "task end, device_id:" << info.device_id << ", channel_id:" << info.channel_id
			<< ", stream_id:" << info.stream_id << ", nUploadResuletCode : " << nUploadResuletCode << ", sUpLoadResultMsg : " << sLog 
			<< ", FileServerInterfaceType:" << info.post_type;
 

		//错误上报
		requester->deletePostDask();

		if (call_back)
			call_back(sUpLoadResultUrl, nUploadResuletCode, sUpLoadResultMsg);
		else
			InfoL << "SendFileToFileServerMgr call_back is NULL, will not hook result to java";

	}, info.waite_time
	);

}
