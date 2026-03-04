#pragma once
#include "MediaZlk.h"
#include "PlayBackCommonDef.h"
#include "PS_Packet_Packaging.h"
#include "utilities.h"
#include "mpeg-ps.h"
extern "C" {
#include "libavcodec/avcodec.h"
}
 
#include <thread>
#include <mutex>
 
#include <algorithm>
using namespace std;
#include <pthread.h>
#define RTP_HDR_LEN 12
class CSemaPhore
{
public:
	CSemaPhore(int value = 0) :count(value) {}

	void wait()
	{
		unique_lock<mutex> lck(mtk);
		if (--count < 0)
			cv.wait(lck);
	}

	void signal()
	{
		unique_lock<mutex> lck(mtk);
		if (++count <= 0)
			cv.notify_one();
	}

private:
	int count;
	mutex mtk;
	condition_variable cv;
};

enum E_STORAGE_SPACE_TYPE
{
	E_STORAGE_SPACE_TYPE_LOCAL_DISK = 1 ,
	E_STORAGE_SPACE_TYPE_SU_YAN_CLOUD = 2,

};
#define PID_PLAY_BACK_TYPE  1
#define PID_PLAY_BACK_MEDIA_URL  1

class CPlayBackEntityBase
{
public:
	CPlayBackEntityBase(_tagPlayBackStart *pStartInfo=NULL);
virtual	~CPlayBackEntityBase();
public:
static 	CPlayBackEntityBase *CreatePlayBackEntityByType(E_STORAGE_SPACE_TYPE);
public:
	virtual	E_PLAY_BACK_ERROR Initialize(void *, int nSize);
    virtual	E_PLAY_BACK_ERROR ExePlayBackCommand(_tagPlayBackCmdBase*);
	std::string GetPlayBackSessionID();
	std::string GetPlayBackSSRC();

public:
	E_PLAY_BACK_ERROR SetProperty(int nPID, void *, int nSize);
	void   SetBaseInfo(_tagPlayBackStart startInfo);
public:
			void OnHeartPulse();
	virtual	void OnPlayStoped();
	E_PLAY_BACK_STATE GetPlayState() 
	{
		return m_ePlayState;
	}
	unsigned int GetPlayOverTime() { return m_llPlayOverTime; }
protected:
	void ReleaseSource();
protected:
	E_PLAY_BACK_ERROR SetVMediaInfo(V_MEDIA_BASEINFO info);
	E_PLAY_BACK_ERROR SetAMediaInfo(A_MEDIA_BASEINFO info);
	void OnReadVideo(   bool bKeyFrame,unsigned char *pData, int nSize,   long long ullTime);
	void OnReadAudio( unsigned char *pData, int nSize,   long long ullTime);
	void OnPsData(unsigned char *pData, int nSize);
	void  SendRtpPacket(const char * data, int length);
	void  AddPlayBackCmdTask(_tagPlayBackCmdBase*);
	void  SetSpeed(int nSpeed);

	void  OnReadFileOver();
	
	/*
	* libmpeg回调
	*/
	static void* ps_alloc(void* /*param*/, size_t bytes);
	static void ps_free(void* /*param*/, void* /*packet*/);
	static int ps_write(void* param, int stream, void* packet, size_t bytes);

	//生成adts头
	bool adts_header(char * const p_adts_header, const int data_length, const int profile, const int sample_rate, const int channels);

	//libmpeg初始化
	bool init_libmpeg(AVCodecID video_id, int& video_trackID, AVCodecID audio_id, int& audio_trackID);
	//使用libmpeg打包PS
	void pack_video_to_ps_bylibmpeg(int track_id, unsigned char *pData, int nSize, int64_t pts, int64_t dts, bool bKeyFrame);
	void pack_audio_to_ps_bylibmpeg(int track_id, unsigned char *pData, int nSize, int64_t pts, int64_t dts, bool bKeyFrame,
		int profile, int sample_rate, int channels);

protected:
	ps_muxer_t* m_psmuxer;

	int  m_SocketToLocalMediaKit=-1;/*һ��Socket ���͵����ص�CMICT_MediaKit*/
	std::string  m_strMediaUrl;/*Media Url*/
	int  m_nCurSpeed = 1;/*1 NormalSpeed ;2 Double Speed;  -1  1/2 ; -2 1/4;0 Pause    */

	unsigned long long m_ullStartTime = 0;
	unsigned long long m_ullFirstInputTime = 0;
	unsigned long long m_ullPrevInputTime = 0;



	unsigned long long m_ullCurPSTime = 0;
	unsigned long long m_ullFirstPSTime = 0;
	unsigned long long m_ullPrevPSTime = 0;

	unsigned int  m_uCurRTPTime = 0;

	int m_nVFrameRate = 25;
	int m_nASample = 8000;
	int m_nAChannel = 1;

	V_MEDIA_BASEINFO  m_MediaVInfo;
	A_MEDIA_BASEINFO   m_MediaAInfo;

	std::string m_strPlayBackSessionID;
	

	CPSPackaging m_PsMuxer;
	CSemaPhore  m_SemaPhore;


	int m_nVFrameTotalReadCount = 0;
	int m_nAFrameTotalReadCount = 0;
protected:
	unsigned char *m_pVideoPsMuxBuffer = NULL;
	unsigned char *m_pAudioPsMuxBuffer = NULL;
	unsigned short m_uSRtpSeqNo = 0;
	unsigned int   m_unSSRC = 0;
	char m_szRtpHead[RTP_HDR_LEN];
	char m_szRtpPacket[RTP_HDR_LEN + 1400];
	E_PLAY_TYPE m_ePlayBackType = E_PLAY_TYPE_UNKNOWN ;
	volatile	E_PLAY_BACK_STATE  m_ePlayState = E_PLAY_BACK_STATE_UNSTART;
	bool m_bConToCMICTMedia = false;
	long long m_llPlayOverTime = 0;

	int m_nTotalVideoFrameCount = 1;
	
	Mutex m_MutexForProperty;

	list<_tagPlayBackCmdBase*>m_PlayBackTaskList;
	int  m_nDurSeconds = 0;

	std::string m_strBeginTime;
	std::string m_strEndTime;
	_tagPlayBackStart  m_PlayStartInfo;
	std::string m_sStreamIDInMediaKit;
};
 
extern int g_nUseMediaKitStreamID;