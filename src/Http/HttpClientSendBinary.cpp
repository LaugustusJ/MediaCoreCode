/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#include <cstdlib>
#include "Util/base64.h"
#include "HttpClientSendBinary.h"
#include "Common/config.h"
#include <math.h>
#include "jsoncpp/json.h"

using namespace std;
using namespace toolkit;

extern std::string deleteFrontAndLastQuotes(std::string str);

namespace mediakit {

	static std::map<std::string, HttpClientSendBinary::Ptr> s_HttpClinetSendBinaryPtrMap;
	static std::recursive_mutex  s_HttpClientSendBinaryPtrMapMutex;

void HttpClientSendBinary::sendRequest(const string &url) {
    clearResponse();
    _url = url;
    auto protocol = FindField(url.data(), NULL, "://");
    uint16_t port;
    bool is_https;
    if (strcasecmp(protocol.data(), "http") == 0) {
        port = 80;
        is_https = false;
    } else if (strcasecmp(protocol.data(), "https") == 0) {
        port = 443;
        is_https = true;
    } else {
        auto strErr = StrPrinter << "非法的http url:" << url << endl;
        throw std::invalid_argument(strErr);
    }

    auto host = FindField(url.data(), "://", "/");
    if (host.empty()) {
        host = FindField(url.data(), "://", NULL);
    }
    _path = FindField(url.data(), host.data(), NULL);
    if (_path.empty()) {
        _path = "/";
    }
    //重新设置header，防止上次请求的header干扰
    _header = _user_set_header;
    auto pos = host.find('@');
    if (pos != string::npos) {
        //去除？后面的字符串
        auto authStr = host.substr(0, pos);
        host = host.substr(pos + 1, host.size());
        _header.emplace("Authorization", "Basic " + encodeBase64(authStr));
    }
    auto host_header = host;
    splitUrl(host, host, port);
    _header.emplace("Host", host_header);
    //_header.emplace("User-Agent", kServerName);
    //_header.emplace("Connection", "keep-alive");
    //_header.emplace("Accept", "*/*");
	//_header.emplace("Content-Length", to_string(_iBinaryTotalSize));
	_header.emplace("Content-Type", "application/json");
	//_header.emplace("Cache-Control", "no-cache");
    //_header.emplace("Accept-Language", "zh-CN,zh;q=0.8");
	_header.emplace("Agent-Role", "Your_Role");

    bool host_changed = (_last_host != host + ":" + to_string(port)) || (_is_https != is_https);
    _last_host = host + ":" + to_string(port);
    _is_https = is_https;

    auto cookies = HttpCookieStorage::Instance().get(_last_host, _path);
    _StrPrinter printer;
    for (auto &cookie : cookies) {
        printer << cookie->getKey() << "=" << cookie->getVal() << ";";
    }
    if (!printer.empty()) {
        printer.pop_back();
        _header.emplace("Cookie", printer);
    }

    if (!alive() || host_changed) {
        startConnect(host, port, _wait_header_ms);
    } else {
        SockException ex;
        onConnect_l(ex);
    }
}

void HttpClientSendBinary::clear() {
    _url.clear();
    _user_set_header.clear();
    //_body.reset();
    _method.clear();
    clearResponse();

	_res_body.clear();
	_on_result = nullptr;
}

void HttpClientSendBinary::clearResponse() {
    _complete = false;
    _header_recved = false;
    _recved_body_size = 0;
    _total_body_size = 0;
    _parser.Clear();
    _chunked_splitter = nullptr;
    _wait_header.resetTime();
    _wait_body.resetTime();
    _wait_complete.resetTime();
    HttpRequestSplitter::reset();
}

void HttpClientSendBinary::setMethod(string method) {
    _method = std::move(method);
}

void HttpClientSendBinary::setHeader(HttpHeader header) {
    _user_set_header = std::move(header);
}

HttpClientSendBinary &HttpClientSendBinary::addHeader(string key, string val, bool force) {
    if (!force) {
        _user_set_header.emplace(std::move(key), std::move(val));
    } else {
        _user_set_header[std::move(key)] = std::move(val);
    }
    return *this;
}

//void HttpClientSendBinary::setBody(string body) {
//    _body.reset(new HttpStringBody(std::move(body)));
//}
//
//void HttpClientSendBinary::setBody(HttpBody::Ptr body) {
//    _body = std::move(body);
//}

void HttpClientSendBinary::setBinaryFileName(std::string binaryFileName)
{
	_strBinary_file_path = binaryFileName;
	char pID[10];
	make_rand_str(pID, sizeof(pID), 10);
	_strBinaey_file_id = pID;
	int str_pos = str_pos = binaryFileName.rfind("/");
	if (str_pos == std::string::npos)
		str_pos = str_pos = binaryFileName.rfind("\\");
	if (str_pos != std::string::npos)
		_strBinary_file_name = binaryFileName.substr(str_pos + 1);
	else
		_strBinary_file_name = binaryFileName;

	_pBinary_file_ptr = fopen(binaryFileName.c_str(), "rb");
	if (_pBinary_file_ptr)
	{
		fseek(_pBinary_file_ptr, 0, SEEK_END);
		_iBinary_total_size = ftell(_pBinary_file_ptr);
		fseek(_pBinary_file_ptr, 0, SEEK_SET);
		_iChunk_total_num = ceil(_iBinary_total_size / float(E_CHUNK_SIZE));
		if (_iChunk_total_num > 100)
			WarnL << "_iChunk_total_num: " << _iChunk_total_num << "文件服务器不支持100个chunk上传，上传视频可能无法观看";
	}
	else
	{
		WarnL << "open" << binaryFileName << "failed, check is exist or not!";
	}
}

const Parser &HttpClientSendBinary::response() const {
    return _parser;
}

ssize_t HttpClientSendBinary::responseBodyTotalSize() const {
    return _total_body_size;
}

size_t HttpClientSendBinary::responseBodySize() const {
    return _recved_body_size;
}

const string &HttpClientSendBinary::getUrl() const {
    return _url;
}

void HttpClientSendBinary::onConnect(const SockException &ex) {
    onConnect_l(ex);
}

void HttpClientSendBinary::onConnect_l(const SockException &ex) {
    if (ex) {
        onResponseCompleted_l(ex);
        return;
    }

	std::shared_ptr<HttpClientSendBinary> strong_self = std::dynamic_pointer_cast<HttpClientSendBinary>(shared_from_this());
	{
		std::lock_guard<std::recursive_mutex> lck(s_HttpClientSendBinaryPtrMapMutex);
		s_HttpClinetSendBinaryPtrMap.emplace(_strBinary_file_path, strong_self);
	}

	flushOneChunk();
}

void HttpClientSendBinary::onRecv(const Buffer::Ptr &pBuf) {
    _wait_body.resetTime();
    HttpRequestSplitter::input(pBuf->data(), pBuf->size());
}

void HttpClientSendBinary::onErr(const SockException &ex) {
    onResponseCompleted_l(ex);
}

ssize_t HttpClientSendBinary::onRecvHeader(const char *data, size_t len) {
    _parser.Parse(data);
    if (_parser.Url() == "302" || _parser.Url() == "301") {
        auto new_url = _parser["Location"];
        if (new_url.empty()) {
            throw invalid_argument("未找到Location字段(跳转url)");
        }
        if (onRedirectUrl(new_url, _parser.Url() == "302")) {
            HttpClientSendBinary::sendRequest(new_url);
            return 0;
        }
    }

    checkCookie(_parser.getHeader());
    onResponseHeader(_parser.Url(), _parser.getHeader());
    _header_recved = true;

    if (_parser["Transfer-Encoding"] == "chunked") {
        //如果Transfer-Encoding字段等于chunked，则认为后续的content是不限制长度的
        _total_body_size = -1;
        _chunked_splitter = std::make_shared<HttpChunkedSplitter>([this](const char *data, size_t len) {
            if (len > 0) {
                _recved_body_size += len;
                onResponseBody(data, len);
            } else {
                _total_body_size = _recved_body_size;
                onResponseCompleted_l(SockException(Err_success, "success"));
				WarnL << "file server reply contains Transfer-Encoding:chunked";
            }
        });
        //后续为源源不断的body
        return -1;
    }

    if (!_parser["Content-Length"].empty()) {
        //有Content-Length字段时忽略onResponseHeader的返回值
        _total_body_size = atoll(_parser["Content-Length"].data());
    } else {
        _total_body_size = -1;
    }

    if (_total_body_size == 0) {
        //后续没content，本次http请求结束
        onResponseCompleted_l(SockException(Err_success, "success"));
        return 0;
    }

    //当_total_body_size != 0时到达这里，代表后续有content
    //虽然我们在_total_body_size >0 时知道content的确切大小，
    //但是由于我们没必要等content接收完毕才回调onRecvContent(因为这样浪费内存并且要多次拷贝数据)
    //所以返回-1代表我们接下来分段接收content
    _recved_body_size = 0;
    return -1;
}

void HttpClientSendBinary::onRecvContent(const char *data, size_t len) {
    //if (_chunked_splitter) {
    //    _chunked_splitter->input(data, len);
    //    return;
    //}
    _recved_body_size += len;
    if (_total_body_size < 0) {
        //不限长度的content
        onResponseBody(data, len);
        return;
    }

    //固定长度的content
    if (_recved_body_size < (size_t) _total_body_size) {
        //content还未接收完毕
        onResponseBody(data, len);
        return;
    }

    if (_recved_body_size == (size_t)_total_body_size) {
        //content接收完毕
        onResponseBody(data, len);

		//检查文件服务器回复消息
		if (!checkHttpResponse())
			return;

		//继续发送
		if (isFlushOver())
		{
			onResponseCompleted_l(SockException(Err_success, "success"));
		}
		else
		{
			clearResponse();
			std::shared_ptr<HttpClientSendBinary> strong_self = std::dynamic_pointer_cast<HttpClientSendBinary>(shared_from_this());

			getPoller()->doDelayTask(1000, [strong_self]() {
				if (strong_self && !strong_self->isFlushOver())
				{
					strong_self->flushOneChunk();
					return false;
				}
			});
		}
        return;
    }

    //声明的content数据比真实的小，断开链接
    onResponseBody(data, len);
    throw invalid_argument("http response content size bigger than expected");
}

void HttpClientSendBinary::flushOneChunk()
{
	if (_pBinary_file_ptr == NULL)
	{
		onResponseCompleted_l(SockException(Err_other, "open " + _strBinary_file_path + " failed, will stop http post request!"));
		WarnL << "_pBinary_file_ptr is NULL, return";
		return;
	}
	if (_iChunk_cur_num > _iChunk_total_num)
	{
		onResponseCompleted_l(SockException(Err_other, "chunk_cur_num: " + std::to_string(_iChunk_cur_num) + " , chunk_total_num: " + std::to_string(_iChunk_total_num)));
		WarnL << "flushOneChunk failed, _iChunk_cur_num: " << _iChunk_cur_num << "_iChunk_total_num: " << _iChunk_total_num;
		return;
	}
	InfoL << " will send chunk num: " << _iChunk_cur_num + 1 << ", _iChunk_total_num: " << _iChunk_total_num << ", upload file path: " << _strBinary_file_path;
	int read_size = 0;
	memset(_pBinaryData, 0, ChunkInfo::E_CHUNK_SIZE);
	read_size = fread(_pBinaryData, 1, ChunkInfo::E_CHUNK_SIZE, _pBinary_file_ptr);
	if (read_size > 0)
	{
		_iChunk_cur_num++;
		sendOneChunk(_iChunk_cur_num, _strBinaey_file_id, _pBinaryData, read_size, _pJsonBuf);
	}
}

void HttpClientSendBinary::sendOneChunk(int chunkNumNum, std::string binaryID, char* pBinaryData, int binarySize, char* pJsonBuf)
{
	long tempInt = 0;
	std::string str_json;
	for (int i = 0; i < binarySize; i++)
	{
		tempInt = pBinaryData[i];
		str_json += std::to_string(tempInt) + ",";
	}
	str_json.erase(str_json.end() - 1);
	memset(pJsonBuf, 0, E_PALOAD_JSON_SIZE);

	if (_pPyload_type == ChunkInfo::E_PALOAD_JSON_STRING_TYPE_FILEID)
	{
		sprintf(pJsonBuf, PALOAD_JSON_STRING_TYPE_FILEID, _file_id.c_str(), chunkNumNum, ChunkInfo::E_CHUNK_SIZE, _iBinary_total_size, _iChunk_total_num, binarySize, binaryID.c_str(), _strBinary_file_name.c_str(), str_json.c_str());
	}
	else
	{
		sprintf(pJsonBuf, PALOAD_JSON_STRING_TYPE_NOID, chunkNumNum, ChunkInfo::E_CHUNK_SIZE, _iBinary_total_size, _iChunk_total_num, binarySize, binaryID.c_str(), _strBinary_file_name.c_str(), str_json.c_str());
	}

	tempInt = strlen(pJsonBuf);

	//send head
	_StrPrinter printer;
	printer << _method + " " << _path + " HTTP/1.1\r\n";
	for (auto &pr : _header) {
		printer << pr.first + ": ";
		printer << pr.second + "\r\n";
	}
	printer << "Content-Length" << ": " << to_string(tempInt) << "\r\n";


	SockSender::send(printer << "\r\n");

	//send payload
	if (SockSender::send(pJsonBuf, strlen(pJsonBuf)) < 0)
	{
		//发送数据失败，不需要回滚数据，因为发送前已经通过isSocketBusy()判断socket可写
//所以发送缓存区肯定未满,该buffer肯定已经写入socket
		InfoL << "post to " << _url << "failed";
	}
}

void HttpClientSendBinary::onManager() {
    //onManager回调在连接中或已连接状态才会调用

    if (_wait_complete_ms > 0) {
        //设置了总超时时间
        if (!_complete && _wait_complete.elapsedTime() > _wait_complete_ms) {
            //等待http回复完毕超时
            shutdown(SockException(Err_timeout, "send binary to server: wait http response complete timeout"));
            return;
        }
        return;
    }

    //未设置总超时时间
    if (!_header_recved) {
        //等待header中
        if (_wait_header.elapsedTime() > _wait_header_ms) {
            //等待header中超时
            shutdown(SockException(Err_timeout, "send binary to server: wait http response header timeout"));
            return;
        }
    } else if (_wait_body_ms > 0 && _wait_body.elapsedTime() > _wait_body_ms) {
        //等待body中，等待超时
        shutdown(SockException(Err_timeout, "send binary to server: wait http response body timeout"));
        return;
    }
}

void HttpClientSendBinary::onResponseCompleted_l(const SockException &ex) {
    if (_complete) {
        return;
    }
    _complete = true;
    _wait_complete.resetTime();

    if (!ex) {
        //确认无疑的成功
		onResponseCompleted(ex);
        return;
    }

    //确认无疑的失败
    onResponseCompleted(ex);
}

bool HttpClientSendBinary::waitResponse() const {
    return !_complete && alive();
}

bool HttpClientSendBinary::isHttps() const {
    return _is_https;
}

void HttpClientSendBinary::checkCookie(HttpClientSendBinary::HttpHeader &headers) {
    //Set-Cookie: IPTV_SERVER=8E03927B-CC8C-4389-BC00-31DBA7EC7B49;expires=Sun, Sep 23 2018 15:07:31 GMT;path=/index/api/
    for (auto it_set_cookie = headers.find("Set-Cookie"); it_set_cookie != headers.end(); ++it_set_cookie) {
        auto key_val = Parser::parseArgs(it_set_cookie->second, ";", "=");
        HttpCookie::Ptr cookie = std::make_shared<HttpCookie>();
        cookie->setHost(_last_host);

        int index = 0;
        auto arg_vec = split(it_set_cookie->second, ";");
        for (string &key_val : arg_vec) {
            auto key = FindField(key_val.data(), NULL, "=");
            auto val = FindField(key_val.data(), "=", NULL);

            if (index++ == 0) {
                cookie->setKeyVal(key, val);
                continue;
            }

            if (key == "path") {
                cookie->setPath(val);
                continue;
            }

            if (key == "expires") {
                cookie->setExpires(val, headers["Date"]);
                continue;
            }
        }

        if (!(*cookie)) {
            //无效的cookie
            continue;
        }
        HttpCookieStorage::Instance().set(cookie);
    }
}

void HttpClientSendBinary::setHeaderTimeout(size_t timeout_ms) {
    CHECK(timeout_ms > 0);
    _wait_header_ms = timeout_ms;
}

void HttpClientSendBinary::setBodyTimeout(size_t timeout_ms) {
    _wait_body_ms = timeout_ms;
}

void HttpClientSendBinary::setCompleteTimeout(size_t timeout_ms) {
    _wait_complete_ms = timeout_ms;
}

void HttpClientSendBinary::onResponseHeader(const string &status, const HttpHeader &headers) {
	_res_body.clear();
}

void HttpClientSendBinary::onResponseBody(const char *buf, size_t size)
{
	_res_body.append(buf, size);
}

void HttpClientSendBinary::onResponseCompleted(const SockException &ex) {
	const_cast<Parser &>(response()).setContent(std::move(_res_body));
	if (_on_result) {
		_on_result(ex, response());
		_on_result = nullptr;
	}
}

static inline bool is_base64(unsigned char c) {
	return (isalnum(c) || (c == '+') || (c == '/'));
}

void HttpClientSendBinary::make_rand_str(char *pchStr, int iLen, int num)
{
	time_t tCurTime = 0;

	int iRandValue = 0;
	int i = 0;
	unsigned int state = 0;

	if (NULL == pchStr || iLen <= 0)
	{
		return;
	}

	tCurTime = time(NULL);
	//printf("\n***%ld***%u**\n", tCurTime, (unsigned int)tCurTime);
	srand((unsigned int)tCurTime);


	for (i = 0; i < num; i++)
	{
		iRandValue = rand();
		snprintf(pchStr, iLen, "%d", iRandValue);
		//printf("\n====%s====\n", pchStr);
	}
	return;
}

void HttpClientSendBinary::deletePostDask()
{
	releaseBuffer();
	std::lock_guard<std::recursive_mutex> lck(s_HttpClientSendBinaryPtrMapMutex);
	s_HttpClinetSendBinaryPtrMap.erase(_strBinary_file_path);
}

bool HttpClientSendBinary::checkHttpResponse()
{
	const_cast<Parser &>(response()).setContent(_res_body);
	if (_parser.Url() != "200")
	{
		onResponseCompleted_l(SockException(Err_other, "file server replise error, error info: " + _parser.Url()));
		return false;
	}
	else
	{
		Json::Value json_result, json_head;
		Json::Reader reader;

		if (reader.parse(_res_body, json_result))
		{
			json_head = json_result["head"];
			std::string err_code_str = json_head["code"].toStyledString();
			err_code_str = deleteFrontAndLastQuotes(err_code_str);
			int err_code = atoi(err_code_str.c_str());
			if (err_code)			//错误码不为0则结束发送
			{
				std::string msg = json_head["msg"].toStyledString();
				msg = deleteFrontAndLastQuotes(msg);
				std::string str = std::string("file server replise with an error code: ") + err_code_str + std::string(" msg: ") + msg;
				onResponseCompleted_l(SockException(Err_other, str));
				return false;
			}

			if (_file_id.length() == 0 && _pPyload_type == ChunkInfo::E_PALOAD_JSON_STRING_TYPE_FILEID)
			{
				Json::Value json_body = json_result["body"];
				std::string  temp_id = json_body["fileId"].toStyledString();
				_file_id = deleteFrontAndLastQuotes(temp_id);
			}
		}
		else
		{
			WarnL << "parse file server response error, reply info: " << _res_body;
			onResponseCompleted_l(SockException(Err_other, "parse file server response error, reply info: " + _res_body));
			return false;
		}
	}
	return true;
}

} /* namespace mediakit */
