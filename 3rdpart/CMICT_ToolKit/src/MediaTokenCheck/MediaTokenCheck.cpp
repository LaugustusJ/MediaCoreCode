#include "MediaTokenCheck.h"

/*
static char *pTestEncodeSrc = "{\
\"mediaBeginTime\":\"1212312312\",\
\"mediaInvalideTimeLen\" : \"120\",\
\"mediaStramID\" : \"12345678\",\
\"mediaTockenType\" : \"flv\"\
}";*/
char *pTestCode = "346120000000001D0B170C2B1B0B1024482D46654D300410130806085746460C16003D361F38343837616E04066F7F7514720210077F137B7E7A71127E000D0D007F52554B4D760804092E133B1A134A254D7D512E43080B1B434B2A0C08175148763A29282F38184D4D4F5219272F30667B7175707F7C7D7873757B716A32";
static char *pTestEncodeSrc = "{\"mediaInvalideTimeLen\":\"120\", \
\"mediaStramID\" : \
\"0BEBDD12\", \
\"mediaTockenType\" : \"flv\", \
\"mediaBeginTime\" : \"1625438198\"}";
static int hex_char_value(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	else if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	else if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	assert(0);
	return 0;
}
CMediaTokenCheck::CMediaTokenCheck()
{
#ifdef WIN32
	int nLen = strlen(pTestCode);
	//char *pAscallArr = new char[nLen];
	//memset(pAscallArr, 0, nLen);
	/*for (int i = 0; i < nLen; i += 2)
	{
		 
		pAscallArr[i / 2] = hex_char_value(pTestCode[i])*16 + hex_char_value(pTestCode[i+1]);
	}*/
	//SetMediaSessionTokenValue(pTestEncodeSrc);
	//SetMediaSessionTokenValue(pTestCode);
	//SetMediaSessionTokenValue(pAscallArr);
	//IsOverLimiteTime();

#endif
}


CMediaTokenCheck::~CMediaTokenCheck()
{
}
void CMediaTokenCheck::SetMediaSessionTokenValue(std::string sData)
{
	return SetMediaSessionTokenValue((char*)sData.c_str(), sData.length());
}
 void CMediaTokenCheck::SetMediaSessionTokenValue(char *pData,int nLen)
{
	char *pValue = TOCKEN_ENCODE_KEY_XOR_AND;
	char *pPos = pValue;
	int nSrcLen = nLen;
	if (nLen <= 0)
		return;
	char *pTemp = new char[nLen];
	memset(pTemp, 0, nLen);
	int nEndodeLen = strlen(pValue);
	for (int i = 0;  i<nSrcLen; i+=2)
	{	
		pPos = pValue + (i/2)%nEndodeLen;
		std::string sValue2Len = pData + i;
		sValue2Len = sValue2Len.substr(0, 2);
		unsigned char nValue = HexStrToInt(sValue2Len);
		pTemp[i/2] = nValue ^ ((unsigned char)pPos[0]);
	
	}
	m_sMediaSessionTokenValue = pTemp;
	InfoL << "set tocken value " << m_sMediaSessionTokenValue;
	if (!m_jsonParser.parse(pTemp, pTemp +strlen(pTemp) , m_jsonRoot, false))
	{
		m_jsonRoot.clear();
		InfoL << "set tocken value " << m_sMediaSessionTokenValue<< "parser fail";

	}
	else
	{
		 
		ISValideToken();
	}
	delete []pTemp;
}
 bool CMediaTokenCheck::ISValideToken()
 {
	 //check the json member
	 if (!m_jsonRoot.isNull())
		 if(m_jsonRoot.isMember(STR_MEDIA_VALID_TIME) && m_jsonRoot.isMember(STR_MEDIA_STREAM_ID)
		 && m_jsonRoot.isMember(STR_MEDIA_BEGIN_TIME) && m_jsonRoot.isMember("mediaTockenType")
		 //&& m_jsonRoot.isMember(STR_MEDIA_CHANNEL_ID) && m_jsonRoot.isMember(STR_MEDIA_DEVIVE_ID)
		 )
	 {
		 m_llBeginTime = m_jsonRoot[STR_MEDIA_BEGIN_TIME].asInt64();
		 m_llTimeValideValue = m_jsonRoot[STR_MEDIA_VALID_TIME].asInt64();
		 if (m_llTimeValideValue <= 120)
			 m_llTimeValideValue = 5 * 60;
		 else
			 m_llTimeValideValue = m_llTimeValideValue;
		 time_t timeNow=  time(NULL);
		    return true;
	 }
	 InfoL << " invalid token " << m_sMediaSessionTokenValue;
	 return false;
 }
 std::string CMediaTokenCheck::GetMediaStreamID()
 {
	 if (!ISValideToken()|| !m_jsonRoot.isMember(STR_MEDIA_STREAM_ID))
		 return "";
	 std::string sValue = m_jsonRoot[STR_MEDIA_STREAM_ID].asString();
	 return sValue;
 }
 std::string CMediaTokenCheck::GetDeviceID()
 {
	 if (!ISValideToken() || !m_jsonRoot.isMember(STR_MEDIA_DEVIVE_ID))
		 return "";
	 return m_jsonRoot[STR_MEDIA_DEVIVE_ID].asString();
 }
 std::string CMediaTokenCheck::GetChannelID()
 {
	 if (!ISValideToken() || !m_jsonRoot.isMember(STR_MEDIA_CHANNEL_ID))
		 return "";
	 return m_jsonRoot[STR_MEDIA_CHANNEL_ID].asString();
 }
 std::string CMediaTokenCheck::GetMediaBeginTime()
 {
	 if (!ISValideToken() || !m_jsonRoot.isMember(STR_MEDIA_BEGIN_TIME))
		 return "";
	 return m_jsonRoot[STR_MEDIA_BEGIN_TIME].asString();
 }
 std::string CMediaTokenCheck::GetMediaValideTime()
 {
	 if (!ISValideToken() || !m_jsonRoot.isMember(STR_MEDIA_VALID_TIME))
		 return "";
	 return m_jsonRoot[STR_MEDIA_VALID_TIME].asString();
 }
 std::string CMediaTokenCheck::GetMediaTypeInToken()
 {
	 if (!m_jsonRoot.isMember(STR_MEDIA_TOKEN_TYPE)|| m_jsonRoot[STR_MEDIA_TOKEN_TYPE]==Json::nullValue)
		 return "";
	 return m_jsonRoot[STR_MEDIA_TOKEN_TYPE].asString();
 }
std::string CMediaTokenCheck::GetMediaSessionTokenValue()
{
	return m_sMediaSessionTokenValue;
}
unsigned long CMediaTokenCheck::DoCheckMediaSessionWork()
{
	 
	return 0;
}
bool CMediaTokenCheck :: IsOverLimiteTime()
{
	bool bRet = true;
	/*std::string sBeginTime = GetMediaBeginTime();
	std::string sVlideTime = GetMediaValideTime();

	long long llBeginTime = atoi(sBeginTime.c_str());
	long long llValideTime = atoi(sVlideTime.c_str());
	if (llValideTime <= 0)
		llValideTime = 1 * 3600;
	else if (llValideTime > 0 && llValideTime <= 120)
		llValideTime = 7200;
	else
		llValideTime *= 60;
	long long llOverdTime = llBeginTime + llValideTime;
	long long llCurTime = getCurrentMillisecond(1) / 1000;
	if (llCurTime < llOverdTime)
	{
		bRet = false;
	}
	bRet = false;
	if (bRet)
	{
		InfoL << " token value " << m_sMediaSessionTokenValue.c_str();
		InfoL << "begintime " << sBeginTime << " valide time " << sVlideTime << " time*60 is " << llValideTime << " over time " << llOverdTime << " timenow is " << llCurTime;
		InfoL << "Is TockenTime Over  ret " << bRet;
	}*/
	time_t timeNow = time(NULL);
	if (timeNow < m_llTimeValideValue + m_llBeginTime)
	{

		return false;
	}
	InfoL << "  tocken value " << m_sMediaSessionTokenValue<< "time begin"<< m_llBeginTime <<" valide time len"<< m_llTimeValideValue <<" now" << timeNow <<" pass "<< timeNow-(m_llTimeValideValue + m_llBeginTime);

	return true ;
}
bool CMediaTokenCheck::IsValideMediaTypeReq(E_MEDIA_REQ_TYPE type)
{
	return true;
}
bool CMediaTokenCheck::IsValideMediaTypeReq(std::string sType  )
{
	return true;
}