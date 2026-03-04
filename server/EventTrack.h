#pragma once
#include <string>
#include <map>

typedef std::map<std::string, std::string> EventDetail;

struct _tagSipInviteInfo;
extern std::map<std::string /*SSRC */, _tagSipInviteInfo*>g_SipInviteInfoMap;

class EventTrack
{
public:
	static void do_send_event(const std::string &id, const EventDetail &detail);
};

