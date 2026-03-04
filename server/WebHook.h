/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_WEBHOOK_H
#define CMICT_MEDIAKIT_WEBHOOK_H

#include <string>
#include <functional>
#include "jsoncpp/json.h"

//支持json或urlencoded方式传输参数
#define JSON_ARGS

#ifdef JSON_ARGS
typedef Json::Value ArgsType;
#else
typedef mediakit::HttpArgs ArgsType;
#endif

namespace Hook {
	//web hook回复最大超时时间
	extern const std::string kEnable;
	extern const std::string kTimeoutSec;
	extern const std::string kReadRedisSvrIPPortTimeoutSec;

	extern const std::string kOnPublish;
	extern const std::string kOnPlay;
	extern const std::string kOnFlowReport;
	extern const std::string kOnRtspRealm;
	extern const std::string kOnRtspAuth;
	extern const std::string kOnStreamChanged;
	extern const std::string kOnStreamNotFound;
	extern const std::string kOnRecordMp4;
	extern const std::string kOnRecordTs;
	extern const std::string kOnShellLogin;
	extern const std::string kOnStreamNoneReader;
	extern const std::string kOnHttpAccess;
	extern const std::string kOnServerStarted;
	extern const std::string kAdminParams;
	extern const std::string kPlayBackFileOver;
	extern const std::string kDownLoadFileOver;
	extern const std::string kRtpSendError;
    extern const std::string kOnScreenShotResult;
	extern const std::string kOnRecordResult;
	extern const std::string kOnFileServer;
	extern const std::string kOnTransVideoCode;
	extern const std::string kOnStreamInfoReport;
}//namespace Hook

void installWebHook();
void unInstallWebHook();
/**
 * 触发http hook请求
 * @param url 请求地址
 * @param body 请求body
 * @param func 回调
 */
void do_http_hook(const std::string &url, const ArgsType &body, const std::function<void(const Json::Value &, const std::string &)> &func = nullptr);
void do_nats_hook(const std::string &url, const ArgsType &body, const std::function<void(const Json::Value &, const std::string &)> &func = nullptr);
void do_hook(const std::string &url,   ArgsType &body, const std::function<void(const Json::Value &, const std::string &)> &func = nullptr, std::string sHookKey = "");
std::string GetTopicOfHookKey(std::string sHookKey);
std::string   GetUrlByStreamID(  ArgsType &body, std::string &strUrl, std::string sHookValue);
bool AllocStreamSSRCMapInfo(std::string sStreamID, int nWaitMS = 0);

#define APP_RTP_ENCODE_STR  "rtp_encode"

#define APP_MEDIA_PROXY_ENCODE_STR  "media_proxy_encode"
#define APP_MEDIA_PROXY_STR  "media_proxy"
#endif //CMICT_MEDIAKIT_WEBHOOK_H
