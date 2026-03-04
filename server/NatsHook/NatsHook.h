/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef CMICT_MEDIAKIT_NATSHOOK_H
#define CMICT_MEDIAKIT_NATSHOOK_H

#include <string>
#include <functional>
#include "jsoncpp/json.h"
#include <mutex>
using namespace std;
using namespace Json;
using namespace std;
#include "NatsMsgToHttpMsg.h"
#include "Rtp/RtpProcess.h"
#include"AppLayerDataDef/SipInviteInfo.h"
using namespace mediakit ;
//支持json或urlencoded方式传输参数
#define JSON_ARGS

#ifdef JSON_ARGS
typedef Value ArgsType;
#else
typedef HttpArgs ArgsType;
#endif
#ifdef WIN32
#define  WIN_DEBUG_TRACE_SOURCE 0   /*win Debug for trace raw source code ,so will not use nats */
#else
#define  WIN_DEBUG_TRACE_SOURCE 0
#endif
 
#define NOT_FOUND_STREAM  -1 
#define NOT_INVALID_JSON_DATA  -2
 
Json::Value  GetWrapJson(ArgsType body, NATS_MSG_TYPE type= NATS_MSG_TYPE_NOTIFY, const std::string& topic = "");
Json::Value  GetNatsJsonHead(NATS_MSG_TYPE type = NATS_MSG_TYPE_NOTIFY, const std::string& topic = "");
Json::Value  GetNatsRegistJson();

std::string GetTopicOfHookKey(std::string sUrl);
using namespace mediakit;

extern std::map<std::string /*SSRC */, _tagSipInviteInfo*>g_SipInviteInfoMap;
extern std::recursive_mutex  g_SipInviteInfoMapMutex;
#endif //CMICT_MEDIAKIT_WEBHOOK_H
