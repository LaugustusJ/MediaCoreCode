#pragma once
#include <functional>
#include <string>
#include "Common/Parser.h"
#include "Network/Socket.h"
#include "pthread.h"

class SendFileToFileServerMgr
{
public:
	using UpLoadCallBackFunc = std::function<void(std::string& result_url, int& error_code, std::string& error_msg)>;
	enum FileServerInterfaceType
	{
		E_AI_GROUP_INTERFACE = 0,				//AI组文件服务器上传格式
		E_BUSINESS_GROUP_INTERFACE			    //业务中台文件服务器上传格式
	};
	struct UploadFileInfo
	{
		std::string local_file_path;
		std::string local_file_name;
		std::string stream_id;
		std::string device_id;
		std::string channel_id;
		std::string call_id;
		std::string apt_stream_id;
		std::string file_server_url;
		int waite_time = 0;
		FileServerInterfaceType post_type = E_BUSINESS_GROUP_INTERFACE;
	};
	SendFileToFileServerMgr() = delete;
	SendFileToFileServerMgr(UploadFileInfo info, UpLoadCallBackFunc call_back) 
	{ 
		_call_back = call_back;
		SetUploadInfo(info);
	};
	~SendFileToFileServerMgr() {}


	//************************************
	// Access:    public static 
	// Instructions: 将图片或视频异步上传到文件服务器
	//************************************
	static void AysnUploadFileToFileServer(UploadFileInfo info, UpLoadCallBackFunc call_back);

private:
	void SetUploadInfo(UploadFileInfo info);


	//************************************
	// Access:    private 
	// Instructions: 上传到业务中台文件服务器
	//************************************
	void  UpLoadFileUseBusinessInterFace();


	//************************************
	// Access:    private 
	// Instructions: 上传到AI组文件服务器
	//************************************
	void UpLoadFileUseAIInterFace();
	static void* UploadFileThread(void* pThis);
	static int file_server_reply_cb(void* buffer, int size, int nmemb, void* userp)
	{
		std::string* str = dynamic_cast<std::string*>((std::string*)userp);
		str->append((char*)buffer, size * nmemb);
		return nmemb;
	}

private:
	UploadFileInfo _info;
	UpLoadCallBackFunc _call_back = NULL;
};

