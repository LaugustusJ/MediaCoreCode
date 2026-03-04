 
/*!
* \file errorCodeDef.cpp
* \date 2020/10/21 11:11
*
* \author Administrator
* Contact:  this file need be edit at VS 2015
this file must be save as Unicode(UTF-8) 带签名
*
* \brief
*
* TODO: long description
*
* \note
*/
#include "PlayBackErrorDef.h"
#include <string.h>

_tagErrorCodeDescrib s_errorCodeDescribArr[] = {


	{ E_PLAY_BACK_ERROR_UNKNWON ,"fail","未知错误" },
	{ E_PLAY_BACK_ERROR_OK ,"OK","成功" },
	{ E_PLAY_BACK_ERROR_INVALID_PARAM ,"OK","参数无效" },

	{ E_PLAY_BACK_ERROR_NOTIMPL ,	"fail","访问的服务未实现" },
	
	{ E_PLAY_BACK_ERROR_MEM_NO_FULL ,"fail","内存不足" },
	{ E_PLAY_BACK_ERROR_FILE_OPEN_ERROR ,"fail","打开文件失败" },
	{ E_PLAY_BACK_ERROR_RESOURCE_NO_EXCIST ,		"fail","访问资源不存在" },
	{ E_PLAY_BACK_ERROR_RESOURCE_ALREADY_EXCIST ,		"fail","访问资源已经存在" },
	{ E_PLAY_BACK_ERROR_FIND_MEDIA_INFO ,		"fail","查找媒体信息失败" },

	{ E_PLAY_BACK_ERROR_INVALID_JSONDATA ,			"fail","无效的json数据" },
	{ E_PLAY_BACK_ERROR_INVALID_REQ ,			"fail","无效的请求" },
	{ E_PLAY_BACK_ERROR_INVALID_METHOD ,			"fail","无效的方法" },
	{ E_PLAY_BACK_ERROR_FILE_DURATION_ERROR ,			"fail","文件时长异常" },
/*
	{ E_ERROR_CODE_INVALID_HEAD_JSONDATA ,		"fail","无效的json head域" },
	{ E_ERROR_CODE_INVALID_HEAD_APP_CODE_AREA ,"fail","无效的json head appcode域" },
	{ E_ERROR_CODE_INVALID_HEAD_OPRE_TIME_AREA ,"fail","无效的json orpetime 域 " },
	{ E_ERROR_CODE_INVALID_BODY_JSONDATA ,		"fail","无效的json body域" },*/



 
};
std::string  GetOCErrorDescript(E_PLAY_BACK_ERROR code, E_DESCRIBE_LANGUAGE nLauguage)
{
	int nSize = sizeof(s_errorCodeDescribArr) / sizeof(s_errorCodeDescribArr[0]);
	for (int i = 0; i < nSize; i++)
	{
		if (s_errorCodeDescribArr[i].m_eCode == code)
		{
			if (nLauguage == E_DESCRIBE_LANGUAGE_ENG)
				return s_errorCodeDescribArr[i].m_strEng;
			else
			{
				s_errorCodeDescribArr[i].m_strChinise;
				IconvConvertString convert("GB2312", "utf-8");
				char szUtf8[1024];
				memset(szUtf8, 0, 1024);
				if (convert.IsSupport())
				{

#ifdef WIN32
					convert.ConvertCode((char*)s_errorCodeDescribArr[i].m_strChinise.c_str(),
						s_errorCodeDescribArr[i].m_strChinise.length(), szUtf8, 1024);
#else
					return s_errorCodeDescribArr[i].m_strChinise;
#endif
				}
				else
					return s_errorCodeDescribArr[i].m_strEng;
				return szUtf8;
			}

		}
	}
	return "";
}