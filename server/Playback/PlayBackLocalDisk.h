#pragma once

#include "PlayBackBase.h"
extern "C" { //ffmpeg is C code

#include <libavcodec/avcodec.h>
#include <libavcodec/bsf.h>

#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libavdevice/avdevice.h>
#include <libavutil/pixfmt.h>
#include <libavutil/dict.h>
#include <libavutil/version.h>
#include <libavutil/base64.h>
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
#include <libavutil/time.h>
}
class CPlayBackFfmpeg_LocalDisk : public CPlayBackEntityBase {
public:
	CPlayBackFfmpeg_LocalDisk(_tagPlayBackStart *pStartInfo=NULL);
    ~CPlayBackFfmpeg_LocalDisk();
	virtual	E_PLAY_BACK_ERROR ExePlayBackCommand(_tagPlayBackCmdBase*);
protected:
	E_PLAY_BACK_ERROR  OnSpeedCtrl(_tagPlayBackSpeedCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  OnDragCtrl(_tagPlayBackDragCtrl  *pCtrlInfo);
	E_PLAY_BACK_ERROR  OnPauseCtrl(_tagPlayBackPauseCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  OnResumeCtrl(_tagPlayBackResumeCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  OnStopCtrl(_tagPlayBackStopCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  OnStartCtrl(_tagPlayBackStart *pCtrlInfo);
protected:
	E_PLAY_BACK_ERROR  RealOnSpeedCtrl(_tagPlayBackSpeedCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  RealOnDragCtrl(_tagPlayBackDragCtrl  *pCtrlInfo);
	E_PLAY_BACK_ERROR  RealOnPauseCtrl(_tagPlayBackPauseCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  RealOnResumeCtrl(_tagPlayBackResumeCtrl *pCtrlInfo);
	E_PLAY_BACK_ERROR  RealOnStopCtrl(_tagPlayBackStopCtrl *pCtrlInfo);
  
protected:
	void*   RealReadThread();
	static void*   ReadThread(void *);

	E_PLAY_BACK_ERROR OpenReadFile();
	E_PLAY_BACK_ERROR OpenWriteFile();
	E_PLAY_BACK_ERROR ReadStream();
	E_PLAY_BACK_ERROR OnMuxerData(unsigned char *pData, int nSize);
	void  SleepBySpeed(int nSubMS);

	int AvBsfFilter(const AVBitStreamFilter *filter, AVPacket *pPacket, const AVCodecParameters *src, bool &bNeedFree);
		void  InitAvBsfFilter(AVCodecID eType);

		void  DealTaskList();
		bool ShouldQuitThread() { return m_bQuitThread || GetPlayState() == E_PLAY_BACK_STATE_OVER; }
public:
	int m_nInputAudioStreamIndex = -1;
	int m_nInputVideoStreamIndex = -1;
	AVFormatContext *m_pInPutFmtCtx = NULL;
	AVInputFormat *m_pInPutFmt = NULL;
	AVDictionary *m_pOpts = nullptr;
	AVStream *m_pInStreamV = NULL;
	AVStream *m_pInStreamA = NULL;
	bool m_bHasGetKeyFrame;
	int m_nOrgWidth = 0;
	int m_nOrgHeight = 0;



 

	AVCodecParameters *m_pOutCodecPar = NULL;

	int m_nFrameSendTotalCount = 0;
	bool m_bFailRepeat = false;
	bool m_bStop = false;
	std::string m_sSessionID;


	bool  m_bIsRunning = false;
	bool  m_bQuitThread = false;
	bool  m_bIsPaused = false;
	 
	pthread_t  m_hPThread;
	pthread_cond_t m_hPThread_cond;
    pthread_mutex_t m_hPThread_mutex;
	AVBitStreamFilter *m_pVideoFilter = NULL;
	bool m_bDragForKeyFrame = false;
};
 

