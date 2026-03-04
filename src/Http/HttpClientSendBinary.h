/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef Http_HttpClientSendBinary_h
#define Http_HttpClientSendBinary_h

#include <stdio.h>
#include <string.h>
#include <functional>
#include <memory>
#include "Util/util.h"
#include "Util/mini.h"
#include "Network/TcpClient.h"
#include "Common/Parser.h"
#include "HttpRequestSplitter.h"
#include "HttpCookie.h"
#include "HttpChunkedSplitter.h"
#include "strCoding.h"
#include "HttpBody.h"
#include "Poller/Timer.h"

namespace mediakit {

//{
//	"head":{
//		"applicationCode":"test"
//	},
//		"body" : {
//			"chunkNumber":1,				//当前分片页码
//			"chunkSize" : 1,				//固定为 5 * 1024
//			"totalSize" : 1,				//二进制文件的总大小
//			"totalChunks" : 1,				//总的分片页数
//			"currentChunkSize" : 1,			//当前分页二进制文件大小
//			"identifier" : 1,				//唯一ID
//			"bytes" : "文件转二进制",
//			"name" : "文件名"
//		}
//}

class HttpClientSendBinary : public toolkit::TcpClient, public HttpRequestSplitter{
public:
    using HttpHeader = StrCaseMap;
    using Ptr = std::shared_ptr<HttpClientSendBinary>;
	using HttpClientSendBinaryResult = std::function<void(const toolkit::SockException &ex, const Parser &response)>;

	HttpClientSendBinary()
	{
		_pBinaryData = new char[ChunkInfo::E_CHUNK_SIZE];
		_pJsonBuf = new char[ChunkInfo::E_PALOAD_JSON_SIZE];
	}
	~HttpClientSendBinary() override
	{
		releaseBuffer();
		_header.clear();
		_path.clear();
	}

	void startRequester(const string &url, const HttpClientSendBinaryResult &on_result, float timeout_sec) {
		_on_result = on_result;
		setCompleteTimeout(timeout_sec * 1000);
		sendRequest(url);
	}

	/**
	 * 发送http[s]请求
	 * @param url 请求url
	 */
	virtual void sendRequest(const std::string &url);

    /**
     * 重置对象
     */
    virtual void clear();

    /**
     * 设置http方法
     * @param method GET/POST等
     */
    void setMethod(std::string method);

    /**
     * 覆盖http头
     * @param header
     */
    void setHeader(HttpHeader header);

	HttpClientSendBinary &addHeader(std::string key, std::string val, bool force = false);

    ///**
    // * 设置http content
    // * @param body http content
    // */
    //void setBody(std::string body);

    ///**
    // * 设置http content
    // * @param body http content
    // */
    //void setBody(HttpBody::Ptr body);

	/**
	 * 设置要发送二进制文件的FILE指针
	 */
	void setBinaryFileName(std::string binaryFileName);

    /**
     * 获取回复，在收到完整回复后有效
     */
    const Parser &response() const;

    /**
     * 获取回复header声明的body大小
     */
    ssize_t responseBodyTotalSize() const;

    /**
     * 获取已经下载body的大小
     */
    size_t responseBodySize() const;

    /**
     * 获取请求url
     */
    const std::string &getUrl() const;

    /**
     * 判断是否正在等待响应
     */
    bool waitResponse() const;

    /**
     * 判断是否为https
     */
    bool isHttps() const;

    /**
     * 设置从发起连接到接收header完毕的延时，默认10秒
     * 此参数必须大于0
     */
    void setHeaderTimeout(size_t timeout_ms);

    /**
     * 设置接收body数据超时时间, 默认5秒
     * 此参数可以用于处理超大body回复的超时问题
     * 此参数可以等于0
     */
    void setBodyTimeout(size_t timeout_ms);

    /**
     * 设置整个链接超时超时时间, 默认0
     * 该值设置不为0后，HeaderTimeout和BodyTimeout无效
     */
    void setCompleteTimeout(size_t timeout_ms);

	//清除post任务
	void deletePostDask();

	void setPaloadJsonStyle(int style) { _pPyload_type = style; }

protected:

	enum ChunkInfo
	{
		E_PALOAD_JSON_STRING_TYPE_FILEID = 1,		//适配7777发送格式
		E_PALOAD_JSON_STRING_TYPE_NOID = 2,			//适配8888发送格式
		E_CHUNK_SIZE = 1024 * 1024 * 2,				//分片的大小标准，单位byte
		E_PALOAD_JSON_SIZE = E_CHUNK_SIZE * 5 + 300
	};

#define PALOAD_JSON_STRING_TYPE_FILEID \
"{\
\"head\":{\
    \"applicationCode\":\"test\"\
},\
\"body\":{\
    \"fileId\":\"%s\",\
    \"chunkNumber\":\"%d\",\
    \"chunkSize\":\"%d\",\
    \"totalSize\":\"%d\",\
    \"totalChunks\":\"%d\",\
    \"currentChunkSize\":\"%d\",\
    \"identifier\":\"%s\",\
    \"name\":\"%s\",\
    \"bytes\":[%s]}\
}"

#define PALOAD_JSON_STRING_TYPE_NOID \
"{\
\"head\":{\
    \"applicationCode\":\"test\"\
},\
\"body\":{\
    \"chunkNumber\":\"%d\",\
    \"chunkSize\":\"%d\",\
    \"totalSize\":\"%d\",\
    \"totalChunks\":\"%d\",\
    \"currentChunkSize\":\"%d\",\
    \"identifier\":\"%s\",\
    \"name\":\"%s\",\
    \"bytes\":[%s]}\
}"

    /**
     * 收到http回复头
     * @param status 状态码，譬如:200 OK
     * @param headers http头
     */
    virtual void onResponseHeader(const std::string &status, const HttpHeader &headers);

    /**
     * 收到http conten数据
     * @param buf 数据指针
     * @param size 数据大小
     */
    virtual void onResponseBody(const char *buf, size_t size);

    /**
     * 接收http回复完毕,
     */
    virtual void onResponseCompleted(const toolkit::SockException &ex);

    /**
     * 重定向事件
     * @param url 重定向url
     * @param temporary 是否为临时重定向
     * @return 是否继续
     */
    virtual bool onRedirectUrl(const std::string &url, bool temporary) { return true; };

	void releaseBuffer()
	{
		if (_pBinaryData)
		{
			delete[] _pBinaryData;
			_pBinaryData = NULL;
		}

		if (_pJsonBuf)
		{
			delete[] _pJsonBuf;
			_pJsonBuf = NULL;
		}

		if (_pBinary_file_ptr)
		{
			fclose(_pBinary_file_ptr);
			_pBinary_file_ptr = NULL;
		}
	}

protected:
    //// HttpRequestSplitter override ////
    ssize_t onRecvHeader(const char *data, size_t len) override;
    void onRecvContent(const char *data, size_t len) override;

    //// TcpClient override ////
    void onConnect(const toolkit::SockException &ex) override;
    void onRecv(const toolkit::Buffer::Ptr &pBuf) override;
    void onErr(const toolkit::SockException &ex) override;
    //void onFlush() override;
    void onManager() override;

private:
	bool checkHttpResponse();
    void onResponseCompleted_l(const toolkit::SockException &ex);
    void onConnect_l(const toolkit::SockException &ex);
    void checkCookie(HttpHeader &headers);
    void clearResponse();

	void sendOneChunk(int chunkNumNum, std::string binaryID, char* pBinaryData, int binarySize, char* pJsonBuf);	//实际发送
	void make_rand_str(char *pchStr, int iLen, int num);		//随机数
	void flushOneChunk();										//发送一个chunk
	int isFlushOver()
	{
		return _iChunk_cur_num == _iChunk_total_num;
	}
private:
    //for http response
    bool _complete = false;
    bool _header_recved = false;
    size_t _recved_body_size;
    ssize_t _total_body_size;
    Parser _parser;
    std::shared_ptr<HttpChunkedSplitter> _chunked_splitter;

    //for request args
    bool _is_https;
    std::string _url;
    HttpHeader _user_set_header;
    //HttpBody::Ptr _body;
    std::string _method;
    std::string _last_host;

    //for this request
    std::string _path;
    HttpHeader _header;

    //for timeout
    size_t _wait_header_ms = 10 * 1000;
    size_t _wait_body_ms = 10 * 1000;
    size_t _wait_complete_ms = 0;
    toolkit::Ticker _wait_header;
    toolkit::Ticker _wait_body;
    toolkit::Ticker _wait_complete;

	std::string _strBinary_file_path;				//视频文件全路径
	std::string _strBinary_file_name;				//视频文件名称
	std::string _strBinaey_file_id;					//视频文件ID
	FILE* _pBinary_file_ptr = NULL;
	int _iBinary_total_size = 0;					//二进制文件大小
	int _iChunk_total_num = 0;						//分页个数
	int _iChunk_cur_num = 0;						//当前页数
	HttpClientSendBinaryResult _on_result = NULL;	//接收http回复回调
	std::string _res_body;							//http回复消息

	char* _pBinaryData = NULL;						//二进制数据
	char* _pJsonBuf = NULL;							//json格式的负载
	int _pPyload_type = E_PALOAD_JSON_STRING_TYPE_NOID;
	std::string _file_id;							//file id
};

} /* namespace mediakit */

#endif /* Http_HttpClientSendBinary_h */
