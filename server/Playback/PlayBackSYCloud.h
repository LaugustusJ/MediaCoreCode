#pragma once

#include "PlayBackBase.h"
#include <aws/s3/S3Client.h>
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

typedef struct CLOUD_IO_BUFFER
{
	unsigned char * buff;
	int m_start = 0;
	int m_end = 0;
	size_t m_size = 0;
	size_t m_capacity = 0;
	recursive_mutex m_Mtx;
	bool init(size_t capacity)
	{
		lock_guard<recursive_mutex> lck(m_Mtx);
		buff = (unsigned char *)malloc(capacity * sizeof(unsigned char));
		if (buff)
		{
			m_capacity = capacity;
			return true;
		}
		return false;
	}
	void release()
	{
		lock_guard<recursive_mutex> lck(m_Mtx);
		if (buff)
		{
			free(buff);
			buff = NULL;
			m_start = 0;
			m_end = 0;
			m_size = 0;
			m_capacity = 0;
		}
	}
	size_t size()
	{
		lock_guard<recursive_mutex> lck(m_Mtx);
		return m_size;
	}
	size_t emptySize()
	{
		lock_guard<recursive_mutex> lck(m_Mtx);
		return m_capacity - m_size;
	}
	bool write(unsigned char* in, size_t n)
	{
		lock_guard<recursive_mutex> lck(m_Mtx);
		if (!in || n > emptySize())
			return false;
		size_t tail = m_capacity - m_end;
		if (tail >= n)
		{
			memcpy(buff + m_end, in, n);
			m_end = (m_end + n) % m_capacity;
		}
		else
		{
			memcpy(buff + m_end, in, tail);
			memcpy(buff, in + tail , n - tail);
			m_end = n - tail;
		}
		m_size += n;
		return true;
	}

	size_t read(unsigned char* out, size_t maxnum)
	{
		lock_guard<recursive_mutex> lck(m_Mtx);
		if (!out)
			return 0;
		size_t true_num = (std::min)(m_size, maxnum);
		if (m_end >= m_start)
		{
			memcpy(out, buff + m_start, true_num);
			m_start = m_start + true_num;
		}
		else
		{
			size_t tail = m_capacity - m_start;
			if (tail >= true_num)
			{
				memcpy(out, buff + m_start, true_num);
				m_start = m_start + true_num ;
			}
			else
			{
				memcpy(out, buff + m_start, tail);
				memcpy(out + tail, buff, true_num - tail);
				m_start = true_num - tail;
			}

		}
		m_size -= true_num;
		return true_num;
	}

}CLOUD_IO_BUFFER;

class CPlayBackFfmpeg_SYCloud : public CPlayBackEntityBase {
public:
	static void InitApi();
	static void UnInitApi();
	void InitS3Client();
	bool GetObject(const Aws::String& objectKey, const Aws::String& fromBucket);
	CPlayBackFfmpeg_SYCloud(_tagPlayBackStart *pStartInfo=NULL);
    ~CPlayBackFfmpeg_SYCloud();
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

	void*   RealDownloadThread();
	static void*   DownloadThread(void *);

	E_PLAY_BACK_ERROR OpenReadFile();
	E_PLAY_BACK_ERROR OpenWriteFile();
	E_PLAY_BACK_ERROR ReadStream();
	E_PLAY_BACK_ERROR OnMuxerData(unsigned char *pData, int nSize);
	void  SleepBySpeed(int nSubMS);

	int AvBsfFilter(const AVBitStreamFilter *filter, AVPacket *pPacket, const AVCodecParameters *src, bool &bNeedFree);
	void  InitAvBsfFilter(AVCodecID eType);

	void  DealTaskList();
	bool ShouldQuitThread() { return m_bQuitThread || GetPlayState() == E_PLAY_BACK_STATE_OVER; }
	bool ShouldDownload();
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

	CSemaPhore  m_DownloadSemaPhore;
	 
	pthread_t  m_hPThread;
	pthread_t  m_hPDownloadThread;
	pthread_cond_t m_hPThread_cond;
    pthread_mutex_t m_hPThread_mutex;
	AVBitStreamFilter *m_pVideoFilter = NULL;
	bool m_bDragForKeyFrame = false;
	Aws::S3::S3Client* m_s3client = NULL;
	size_t m_downloadRangeStart = 0;
	bool m_downloadFinished = false;
	std::string m_objectName;
	std::string m_bucketName;
	CLOUD_IO_BUFFER m_io_buffer;
};
 

