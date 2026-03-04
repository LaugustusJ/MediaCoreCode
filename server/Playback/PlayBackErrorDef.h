#ifndef PLAY_BACK_ERROR_DEF_H
#define PLAY_BACK_ERROR_DEF_H
#include <string>
#include <cstring>
#include <iconv.h>
//using namespace  std;
/*!
* \author Administrator
* \date  this file should be saved as utf8
*/
class IconvConvertString
{
public:
	IconvConvertString() = delete;
	IconvConvertString(const IconvConvertString &) = delete;
	IconvConvertString& operator = (const IconvConvertString &) = delete;
	IconvConvertString(const char *from_charset, const char *to_charset)
	{
		cd = iconv_open(to_charset, from_charset);
#ifdef WIN32
		m_bValide = cd != (void*)-1;
#else
		m_bValide = cd != (void*)-1;
#endif
		m_sFrom = from_charset;
		m_sTo = to_charset;
	}
	~IconvConvertString()
	{
		if (IsSupport())
			iconv_close(cd);
	}
	bool m_bValide = false;
	bool   IsSupport()
	{
		return m_bValide;
	}
	size_t ConvertCode(char *inbuf, size_t inlen, char *outbuf, size_t outlen)
	{
		if (!IsSupport())
		{

			//Write_Log(LOGINFO, "Iconv not support convert from %s to %s ", m_sFrom.c_str(), m_sTo.c_str());
			return -1;
		}

		char **pin = &inbuf;
		char **pout = &outbuf;
		memset(outbuf, 0, outlen);
#ifdef WIN32
		return iconv(cd,  (const char** )pin, (size_t *)&inlen, pout, (size_t *)&outlen);

#else
		return iconv(cd, (char **)pin, (size_t *)&inlen, pout, (size_t *)&outlen);
#endif 
	}

private:
	iconv_t cd;
	std::string m_sFrom;
	std::string m_sTo;


};
enum E_PLAY_BACK_ERROR
{
	E_PLAY_BACK_ERROR_UNKNWON = -1,
	E_PLAY_BACK_ERROR_OK = 0,
	E_PLAY_BACK_ERROR_INVALID_PARAM,
	E_PLAY_BACK_ERROR_NOTIMPL,
	E_PLAY_BACK_ERROR_MEM_NO_FULL,
	E_PLAY_BACK_ERROR_FILE_OPEN_ERROR,
	E_PLAY_BACK_ERROR_RESOURCE_NO_EXCIST,
	E_PLAY_BACK_ERROR_RESOURCE_ALREADY_EXCIST,
	E_PLAY_BACK_ERROR_FIND_MEDIA_INFO,
	E_PLAY_BACK_ERROR_INVALID_JSONDATA,
	E_PLAY_BACK_ERROR_INVALID_REQ,
	E_PLAY_BACK_ERROR_INVALID_METHOD,
	E_PLAY_BACK_ERROR_FILE_DURATION_ERROR
};
#define SUCC_PLAY_BACK(eRet)  (((E_PLAY_BACK_ERROR)(eRet)) == E_PLAY_BACK_ERROR_OK)
 

enum E_DESCRIBE_LANGUAGE
{
	E_DESCRIBE_LANGUAGE_UNKOWN = -1,
	E_DESCRIBE_LANGUAGE_ENG = 0,
	E_DESCRIBE_LANGUAGE_CHI = 1,
};
struct _tagErrorCodeDescrib
{
	E_PLAY_BACK_ERROR  m_eCode;
	std::string  m_strEng;
	std::string  m_strChinise;
};
std::string  GetOCErrorDescript(E_PLAY_BACK_ERROR code, E_DESCRIBE_LANGUAGE nLauguage = E_DESCRIBE_LANGUAGE_CHI);
#endif