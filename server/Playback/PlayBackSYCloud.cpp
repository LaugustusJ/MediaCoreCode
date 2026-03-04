#include "PlayBackSYCloud.h"
#include "pthread.h"
#include <aws/core/Aws.h>
#include <aws/core/auth/AWSCredentialsProvider.h>
#include <aws/s3/model/GetObjectRequest.h>
#include "Common/config.h"
#include "Util/mini.h"

#define SLICE_SIZE 1024000


static Aws::SDKOptions g_options;
void CPlayBackFfmpeg_SYCloud::InitApi()
{
	// g_options.loggingOptions.logLevel = Aws::Utils::Logging::LogLevel::Info;
   Aws::InitAPI(g_options);
}
void CPlayBackFfmpeg_SYCloud::UnInitApi()
{
	Aws::ShutdownAPI(g_options);
}
void CPlayBackFfmpeg_SYCloud::InitS3Client()
{
	if (m_s3client)
		return ;
	
	GET_CONFIG(string, HOST_NAME, PlayBack::kSYCloudHostName);
	GET_CONFIG(string, ACCESS_KEY, PlayBack::kSYCloudAccessKey);
	GET_CONFIG(string, SECRET_KEY, PlayBack::kSYCloudSecretKey);
 
    Aws::Client::ClientConfiguration clientConfig;
    clientConfig.endpointOverride = HOST_NAME;
    clientConfig.scheme = Aws::Http::Scheme::HTTP;
 
 
    m_s3client = new Aws::S3::S3Client(Aws::Auth::AWSCredentials(ACCESS_KEY, SECRET_KEY), clientConfig,
        Aws::Client::AWSAuthV4Signer::PayloadSigningPolicy::Never, false);
}

bool CPlayBackFfmpeg_SYCloud::GetObject(const Aws::String& objectKey, const Aws::String& fromBucket)
{
	if (!m_s3client)
		return false;
	Aws::S3::Model::GetObjectRequest request;
    request.SetBucket(fromBucket);
    request.SetKey(objectKey);

	char strRange[256] = {0};
	sprintf(strRange, "Range:bytes=%d-%d", m_downloadRangeStart, m_downloadRangeStart + SLICE_SIZE - 1);

	request.SetRange(strRange);
	InfoL << "start get object with object:" << objectKey << " bucket:" << fromBucket << " range:" << strRange;
 
    Aws::S3::Model::GetObjectOutcome outcome = m_s3client->GetObject(request);
 
    if (outcome.IsSuccess())
    {
		unsigned char buff[SLICE_SIZE] = {0};
		auto &slice = outcome.GetResultWithOwnership().GetBody();
		size_t downloadSize = 0;
		while (!slice.eof())
		{
			size_t readSize = slice.readsome((char*)buff, SLICE_SIZE);
			if (readSize > 0)
			{
				downloadSize += readSize;
				m_io_buffer.write(buff, readSize);
			}
			else
			{
				break;
			}
		}

		m_downloadRangeStart = m_downloadRangeStart + downloadSize;
		if (downloadSize < SLICE_SIZE)
		{
			m_downloadFinished = true;
		}
		InfoL << "get object slice success";
        return true;
    }
    else
    {
		m_downloadFinished = true;
        auto err = outcome.GetError();
        ErrorL << "Error: GetObject: " <<
            err.GetExceptionName() << ": " << err.GetMessage() << std::endl;
        return false;
    }
}

CPlayBackFfmpeg_SYCloud::CPlayBackFfmpeg_SYCloud(_tagPlayBackStart *pStartInfo)
{
	//av_register_all();
	//avfilter_register_all();
	avformat_network_init();
	av_log_set_level(AV_LOG_ERROR);

	m_io_buffer.init(SLICE_SIZE * 4 + 1);

	pthread_mutex_init(&m_hPThread_mutex, NULL);
	pthread_cond_init(&m_hPThread_cond, NULL);
}


CPlayBackFfmpeg_SYCloud::~CPlayBackFfmpeg_SYCloud()
{
	if (m_s3client)
	{
		m_s3client->DisableRequestProcessing();
		delete m_s3client;
		m_s3client = NULL;
	}
	m_io_buffer.release();
	pthread_mutex_destroy(&m_hPThread_mutex);
    pthread_cond_destroy(&m_hPThread_cond);
}

E_PLAY_BACK_ERROR CPlayBackFfmpeg_SYCloud::ExePlayBackCommand(_tagPlayBackCmdBase*pCmd)
{
	if (!pCmd)
		return E_PLAY_BACK_ERROR_INVALID_PARAM;
	E_PLAY_BACK_CMD_TYPE eCmd = pCmd->GetCommandType();
	switch (eCmd)
	{
	case E_PLAY_BACK_CMD_START:
	case E_DOWN_LOAD_CMD_START:

	{
		 
		return OnStartCtrl((_tagPlayBackStart*)pCmd);
	}
	case E_PLAY_BACK_CMD_SPEED_CTRL:
	case E_DOWN_LOAD_CMD_SPEED_CTRL:

	{
		return OnSpeedCtrl((_tagPlayBackSpeedCtrl*)pCmd);
	}
	case E_PLAY_BACK_CMD_DRAG_CTRL:
	{
		return OnDragCtrl((_tagPlayBackDragCtrl*)pCmd);
	}
	case E_PLAY_BACK_CMD_PAUSE:
	{
		return OnPauseCtrl((_tagPlayBackPauseCtrl*)pCmd);
	}
	case E_PLAY_BACK_CMD_STOP:
	case E_DOWN_LOAD_CMD_STOP:

	{
		return OnStopCtrl((_tagPlayBackStopCtrl*)pCmd);
	}
	case E_PLAY_BACK_CMD_RESUME:
	{
		return OnResumeCtrl((_tagPlayBackResumeCtrl*)pCmd);
	}
	default:
		return E_PLAY_BACK_ERROR_NOTIMPL;
	}
}

E_PLAY_BACK_ERROR  CPlayBackFfmpeg_SYCloud::OnStartCtrl(_tagPlayBackStart *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	if (m_ePlayState == E_PLAY_BACK_STATE_UNSTART)
	{
		eRet = OpenReadFile();
		if (!SUCC_PLAY_BACK(eRet))
		{
			return eRet;
		}
		
		int nRet = 	pthread_create(&m_hPDownloadThread, NULL, DownloadThread, this);
		nRet = 	pthread_create(&m_hPThread, NULL, ReadThread, this);
		m_SemaPhore.wait();
		if (g_nUseMediaKitStreamID > 0)
		{
			int nWaitCount = 0;
			while (m_sStreamIDInMediaKit.length()<=0&&nWaitCount<=50)
			{
				av_usleep(100 * 1000);
				nWaitCount++;
			}
			if (m_sStreamIDInMediaKit.length())
				pCtrlInfo->m_ssrc = m_sStreamIDInMediaKit;
		}
	}
	return eRet;
}

E_PLAY_BACK_ERROR  CPlayBackFfmpeg_SYCloud::OnSpeedCtrl(_tagPlayBackSpeedCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	if (pCtrlInfo->nSpeed ==0)
		m_nCurSpeed = 1;
	else if (pCtrlInfo->nSpeed == 1)
		m_nCurSpeed = 2;
	else if (pCtrlInfo->nSpeed == 2)
		m_nCurSpeed = 4;
	else if (pCtrlInfo->nSpeed == 3)
		m_nCurSpeed = 8;
	else if (pCtrlInfo->nSpeed == 4)
		m_nCurSpeed = 16;
	else if (pCtrlInfo->nSpeed == 5)
		m_nCurSpeed = -2;
	else if (pCtrlInfo->nSpeed == 6)
		m_nCurSpeed = -4;
	else if (pCtrlInfo->nSpeed == 7)
		m_nCurSpeed = -8;
	else
	{
		return E_PLAY_BACK_ERROR_INVALID_PARAM;
	}
	_tagPlayBackSpeedCtrl *pCtrlNew = new _tagPlayBackSpeedCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	return E_PLAY_BACK_ERROR_OK;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_SYCloud::OnDragCtrl(_tagPlayBackDragCtrl  *pCtrlInfo)
{
	if (m_nDurSeconds == 0)
	{
		return E_PLAY_BACK_ERROR_FILE_DURATION_ERROR;
	}
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_OK;
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	if (pCtrlInfo->nSecOffSet <  1 || pCtrlInfo ->nSecOffSet>= m_nDurSeconds)
	{
		return E_PLAY_BACK_ERROR_INVALID_PARAM;
	}
	_tagPlayBackDragCtrl *pCtrlNew = new _tagPlayBackDragCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_SYCloud::OnPauseCtrl(_tagPlayBackPauseCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	_tagPlayBackPauseCtrl *pCtrlNew = new _tagPlayBackPauseCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_SYCloud::OnResumeCtrl(_tagPlayBackResumeCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	_tagPlayBackResumeCtrl *pCtrlNew = new _tagPlayBackResumeCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_SYCloud::OnStopCtrl(_tagPlayBackStopCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	m_bQuitThread = true;
	m_ePlayState = E_PLAY_BACK_STATE_OVER;
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	/*_tagPlayBackStopCtrl *pCtrlNew = new _tagPlayBackStopCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);*/
	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}

bool CPlayBackFfmpeg_SYCloud::ShouldDownload()
{
	if (m_downloadFinished)
		return false;
	if (m_io_buffer.emptySize() < SLICE_SIZE)
		return false;
	return true;
}

void* CPlayBackFfmpeg_SYCloud::DownloadThread(void *pParam)
{
	CPlayBackFfmpeg_SYCloud *pEntity = (CPlayBackFfmpeg_SYCloud*)pParam;
	void* pRet =  pEntity->RealDownloadThread();
	return pRet;
}

void*  CPlayBackFfmpeg_SYCloud::RealDownloadThread()
{
	while (!m_downloadFinished && !m_bQuitThread)
	{
		if (ShouldDownload())
		{
			GetObject(m_objectName, m_bucketName);
			// sleep(1);
		}
		else
		{
			m_DownloadSemaPhore.wait();
		}
	}

	pthread_join(m_hPDownloadThread,NULL);
	return NULL;
}

void*   CPlayBackFfmpeg_SYCloud::ReadThread(void *pParam)
{
	CPlayBackFfmpeg_SYCloud *pEntity = (CPlayBackFfmpeg_SYCloud*)pParam;
	void* pRet =  pEntity->RealReadThread();
	return pRet;
}

void*  CPlayBackFfmpeg_SYCloud::RealReadThread()
{
	m_SemaPhore.signal();
	int ret = 0, i;	
	timeval timeLastRead;
	gettimeofday(&timeLastRead, NULL);
	while (!m_bQuitThread)
	{
		m_bIsRunning = true;
		AVPacket pkt;

		int64_t start_time = 0;
		start_time = av_gettime();	

		bool bIFrame = false;
		bIFrame = false;
		AVStream *in_stream, *out_stream;
		//获取一个AVPacket（Get an AVPacket）
		
		int64_t now_time = 0;
		if(ShouldQuitThread())
			break;
		DealTaskList();
		if(m_bQuitThread)
			break;
		if (ShouldDownload())
		{
			m_DownloadSemaPhore.signal();
		}
		if (m_ePlayState == E_PLAY_BACK_STATE_PAUSEING)
		{
			//记录当前时间 
			usleep(10*1000);
			if (m_bQuitThread)
				break;
			continue;
		}

		av_init_packet(&pkt);
		ret = av_read_frame(m_pInPutFmtCtx, &pkt);
		if (m_bQuitThread)
			break;
		bool bNeedFree = false;
		if (ret < 0)
		{
			if (ret == AVERROR_EOF)
			{
				//OnReadFileOver();
				break;
			}
			//Write_Log(LOGINFO, "Error occurred when read_frame  %s ", in_filename);
			break;
		}
			
		if (pkt.stream_index == m_nInputVideoStreamIndex)
		{
			AVRational time_base = m_pInPutFmtCtx->streams[m_nInputVideoStreamIndex]->time_base;
			AVRational time_base_q = { 1,1000 };
			int64_t pts_time = 0;
			int64_t nTimeDiff = 0;
			if (AV_NOPTS_VALUE == pkt.dts)
			{
				pts_time=pkt.dts= pkt.pts=m_nTotalVideoFrameCount * 1000 / m_MediaVInfo.m_nFrameRate;
			}
			else
			{
					pts_time = av_rescale_q(pkt.dts, time_base, time_base_q);
					
			}
			if (pkt.flags & AV_PKT_FLAG_KEY) 
			{
				bIFrame = true;
				m_bDragForKeyFrame = false;
			}
			else
			{
				if (m_bDragForKeyFrame)
				{
					
				}
					
			}
			if (!m_bDragForKeyFrame)
			{
				in_stream = m_pInPutFmtCtx->streams[m_nInputVideoStreamIndex];
				AvBsfFilter(m_pVideoFilter, &pkt, in_stream->codecpar, bNeedFree);
				OnReadVideo(bIFrame, pkt.data, pkt.size, pts_time);
				/*nTimeDiff = av_gettime() - start_time;
				int nTimeMSUse = nTimeDiff / 1000;*/
				timeval timeNow;
				gettimeofday(&timeNow, NULL);

				long long llTIme = timeNow.tv_sec * 1000000 + timeNow.tv_usec;
				long long llTImeLast = timeLastRead.tv_sec * 1000000 + timeLastRead.tv_usec;
				int nTimeMSUse = (llTIme - llTImeLast) / 1000;
				SleepBySpeed(nTimeMSUse);
				timeLastRead = timeNow;
			}

		
		}
		else if (pkt.stream_index == m_nInputAudioStreamIndex)
		{
			AVRational time_base = m_pInPutFmtCtx->streams[m_nInputAudioStreamIndex]->time_base;
			AVRational time_base_q = { 1,1000 };
			int64_t pts_time = 0;
			int64_t nTimeDiff = 0;
			/*if (AV_NOPTS_VALUE == pkt.dts)
			{
					pts_time = pkt.dts = pkt.pts = m_nTotalVideoFrameCount * 1000 / m_MediaVInfo.m_nFrameRate;
			}
			else
			{
				pts_time = av_rescale_q(pkt.dts, time_base, time_base_q);
				
				
			}*/
			if(!m_bDragForKeyFrame)
				OnReadAudio(pkt.data, pkt.size, pts_time);
		}
		//if(bNeedFree)
			av_packet_unref(&pkt);
	}
end:
	if(m_pInPutFmtCtx)
	avformat_close_input(&m_pInPutFmtCtx);
	m_pInPutFmtCtx = NULL;
	if (ret < 0 && ret != AVERROR_EOF)
	{
		//Write_Log(LOGINFO, "Error occurred.\n");

	}
   m_bIsRunning = false;
   pthread_join(m_hPThread,NULL);
   OnReadFileOver();
   DealTaskList();
   return NULL;
}

void CPlayBackFfmpeg_SYCloud::SleepBySpeed(int nSlideMS)
{
	int nWaitTime = 40*1000;
	MutexProxy proxy(m_MutexForProperty);
	if (m_nCurSpeed >= 0)
	{
		nWaitTime = 1000000 / (m_MediaVInfo.m_nFrameRate*m_nCurSpeed) - nSlideMS;
		 
	}
	else
	{
		int nValue = abs(m_nCurSpeed);
		nWaitTime = (1000000 * nValue / (m_MediaVInfo.m_nFrameRate) - nSlideMS);
	}
	//nWaitTime -= 10000;
	if (nWaitTime <= 0 || nWaitTime >= 1000 * 1000)
	{
		int jj = 0;
	}
	else

	{
		//SleepUs(nWaitTime  );
		av_usleep(nWaitTime);
	}
}

void CPlayBackFfmpeg_SYCloud::InitAvBsfFilter(AVCodecID eType)
{
	if (NULL != m_pVideoFilter)
		return;

	switch (eType) {
	case AV_CODEC_ID_H264:
		m_pVideoFilter = (AVBitStreamFilter *)av_bsf_get_by_name("h264_mp4toannexb");
		break;
	case AV_CODEC_ID_HEVC:
		m_pVideoFilter = (AVBitStreamFilter *)av_bsf_get_by_name("hevc_mp4toannexb");
		break;
	default:
		 
		break;
	}
	if (m_pVideoFilter == NULL)
		InfoL << "InitAvBsfFilter ret " << eType << "NULL ";
	else InfoL << "InitAvBsfFilter ret ok" << eType  ;
}

int CPlayBackFfmpeg_SYCloud::AvBsfFilter(const AVBitStreamFilter *filter, AVPacket *pPacket, const AVCodecParameters *src,
	bool &bNeedFree) //  
{
	bNeedFree = false; //  
	int ret;
	AVBSFContext *ctx = NULL;
	if (!filter)
		return 0;

	ret = av_bsf_alloc(filter, &ctx);
	if (ret < 0)
		return ret;
	ret = avcodec_parameters_copy(ctx->par_in, src);
	if (ret < 0)
		return ret;

	ret = av_bsf_init(ctx);
	if (ret < 0)
		return ret;

	AVPacket pkt = { 0 };
	pkt.data = pPacket->data;
	pkt.size = pPacket->size;

	ret = av_bsf_send_packet(ctx, &pkt);
	if (ret < 0)
		return ret;

	ret = av_bsf_receive_packet(ctx, &pkt);
	if (pkt.data == pPacket->data) //额外处理裸流文件  标准格式 不用往下面走 因为pkt.data没有新的引用。
	{
		uint8_t *poutbuf = (uint8_t *)av_malloc(pkt.size);
		if (!poutbuf) {
			av_packet_unref(&pkt);
			return -1;
		}
		memcpy(poutbuf, pkt.data, pkt.size);
		// av_packet_unref(pPacket);
		pPacket->data = poutbuf;
		pPacket->size = pkt.size;
		bNeedFree = true; //  
		av_packet_unref(&pkt);
		av_bsf_free(&ctx);
		return 1;
		// av_packet_unref(pPacket);
	}

	if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
		return 0;
	else if (ret < 0)
		return ret;

	// uint8_t **poutbuf = &(pPacket->data);
	// int *poutbuf_size = &(pPacket->size);

	uint8_t *poutbuf = (uint8_t *)av_malloc(pkt.size + AV_INPUT_BUFFER_PADDING_SIZE);
	// uint8_t *poutbuf = (uint8_t*)av_realloc(pPacket->data,pkt.size + AV_INPUT_BUFFER_PADDING_SIZE);
	if (!poutbuf) {
		av_packet_unref(&pkt);
		return AVERROR(ENOMEM);
	}
	int poutbuf_size = pkt.size;

	memcpy(poutbuf, pkt.data, pkt.size);

	pPacket->data = poutbuf;
	pPacket->size = poutbuf_size;
	bNeedFree = true; //  

#if 0
	if (pFWrite)
	{
		fwrite(pPacket->data, 1, pPacket->size, pFWrite);
		fflush(pFWrite);
	}
#endif

	av_packet_unref(&pkt);

	/* drain all the remaining packets we cannot return */
	while (ret >= 0) {
		ret = av_bsf_receive_packet(ctx, &pkt);
		av_packet_unref(&pkt);
	}

	av_bsf_free(&ctx);
	return 1;
}


int fill_iobuffer(void * opaque, uint8_t *buf, int bufsize)
{
	int ret = 0;
	CLOUD_IO_BUFFER *io_buffer = (CLOUD_IO_BUFFER *)opaque;
	if (!io_buffer)
	{
		return ret;
	}
	ret = io_buffer->read((unsigned char*)buf, bufsize);
	return ret;
}

E_PLAY_BACK_ERROR CPlayBackFfmpeg_SYCloud::OpenReadFile()
{
	if (m_pInPutFmtCtx)
	 return E_PLAY_BACK_ERROR_OK;
	 
	InitS3Client();
	std::string tmpUrl = m_strMediaUrl;
	int index = tmpUrl.find(":");
	std::string objectName = tmpUrl.substr(0, index);
	std::string fromBucket = tmpUrl.substr(index + 1, tmpUrl.length() - 1);

	// unsigned char buff[SLICE_SIZE +1] = {0};
	// FILE * outputFile = fopen("slice_test.mkv", "w+");
	// do
	// {
	// 	bool res = GetObject(objectName, fromBucket);

	// 	size_t ret = m_io_buffer.read(buff, SLICE_SIZE);
		
	// 	fwrite(buff, ret, 1, outputFile);

	// }while(!m_downloadFinished);

	// fclose(outputFile);

	if (GetObject(objectName, fromBucket))
	{
		m_objectName = objectName;
		m_bucketName = fromBucket;
		m_pInPutFmtCtx = avformat_alloc_context();
		size_t avio_ctx_buffer_size = SLICE_SIZE;
		unsigned char * iobuffer = (unsigned char *)av_malloc(avio_ctx_buffer_size);
		AVIOContext *avio = avio_alloc_context(iobuffer, avio_ctx_buffer_size, 0, &m_io_buffer, fill_iobuffer, NULL, NULL);
		m_pInPutFmtCtx->pb = avio;
		m_pInPutFmtCtx->flags = AVFMT_FLAG_CUSTOM_IO;
		int ret = avformat_open_input(&m_pInPutFmtCtx, "nothing", NULL, NULL);
		if (ret < 0)
			return E_PLAY_BACK_ERROR_FILE_OPEN_ERROR;

		if ((ret = avformat_find_stream_info(m_pInPutFmtCtx, 0)) < 0)
		{
			return E_PLAY_BACK_ERROR_FIND_MEDIA_INFO;
		}
		else
		{
			if (m_pInPutFmtCtx->duration == AV_NOPTS_VALUE)
			{
				WarnL << "no duration found.";
				m_nDurSeconds = 0;
			}
			else 
				m_nDurSeconds = m_pInPutFmtCtx->duration/1000000;
			InfoL << "file " << m_strMediaUrl.c_str() << " find stream count" << m_pInPutFmtCtx->nb_streams;
			for (unsigned int i = 0; i < m_pInPutFmtCtx->nb_streams; i++)
			{
				AVCodecParameters* enc = m_pInPutFmtCtx->streams[i]->codecpar;
				if (!enc)
					continue;
				if (AVMEDIA_TYPE_VIDEO == enc->codec_type && m_nInputVideoStreamIndex < 0)
				{
				

					m_nOrgWidth = enc->width;
					m_nOrgHeight = enc->height;
					m_nInputVideoStreamIndex = i;
					m_pInStreamV = m_pInPutFmtCtx->streams[i];
					m_MediaVInfo.m_nWidth = enc->width;
					m_MediaVInfo.m_nHeight = enc->height;
					if (m_pInPutFmtCtx->streams[i]->r_frame_rate.num>0 && m_pInPutFmtCtx->streams[i]->r_frame_rate.den)
					{
						m_MediaVInfo.m_nFrameRate = m_pInPutFmtCtx->streams[i]->r_frame_rate.num / m_pInPutFmtCtx->streams[i]->r_frame_rate.den;
					}
					else if (m_pInPutFmtCtx->streams[i]->avg_frame_rate.num>0 && m_pInPutFmtCtx->streams[i]->avg_frame_rate.den)
					{
						m_MediaVInfo.m_nFrameRate = m_pInPutFmtCtx->streams[i]->avg_frame_rate.num / m_pInPutFmtCtx->streams[i]->avg_frame_rate.den;

					}
					else 
						m_MediaVInfo.m_nFrameRate = 25;
					if (enc->codec_id == AV_CODEC_ID_H264)
					{
						m_MediaVInfo.m_eVSubType = E_MEDIA_FARME_SUB_TYPE_H264;
					}
					if (enc->codec_id == AV_CODEC_ID_HEVC)
					{
						m_MediaVInfo.m_eVSubType = E_MEDIA_FARME_SUB_TYPE_H265;
					}
					SetVMediaInfo(m_MediaVInfo);
					InitAvBsfFilter(enc->codec_id);	
					InfoL << "file " << m_strMediaUrl.c_str() << " video stream index " << m_nInputVideoStreamIndex<< " type "<< enc->codec_id;
				}
				else if (AVMEDIA_TYPE_AUDIO == enc->codec_type && m_nInputAudioStreamIndex < 0)
				{
					m_nInputAudioStreamIndex = i;
					m_pInStreamA = m_pInPutFmtCtx->streams[i];
					m_MediaAInfo.m_nChannel = enc->channels;
					m_MediaAInfo.m_nSample = enc->sample_rate;
					m_MediaAInfo.m_nSampleBit = enc->bits_per_raw_sample;

					if (enc->codec_id == AV_CODEC_ID_AAC)
					{
						m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_AAC;
					}
					if (enc->codec_id == AV_CODEC_ID_PCM_ALAW)
					{
						m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_PCMA;
					}
					if (enc->codec_id == AV_CODEC_ID_PCM_MULAW)
					{
						m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_PCMU;
					}
					if (enc->codec_id == AV_CODEC_ID_PCM_DVD)
					{
						m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_PCM;
					}
					InfoL << "file " << m_strMediaUrl.c_str() << " video  stream index " << m_nInputVideoStreamIndex << " type " << enc->codec_id;

					SetAMediaInfo(m_MediaAInfo);
				}
			}
			//m_pInPutFmtCtx->streams[m_nInputVideoStreamIndex]->codec->extradata;
		}

		return E_PLAY_BACK_ERROR_OK;
	}
	
	return E_PLAY_BACK_ERROR_FILE_OPEN_ERROR;
}

void  CPlayBackFfmpeg_SYCloud::DealTaskList()
{
	MutexProxy proxy(m_MutexForProperty);
	if (m_PlayBackTaskList.size() > 0)
	{
		list<_tagPlayBackCmdBase*>::iterator iterBegin = m_PlayBackTaskList.begin();
		list<_tagPlayBackCmdBase*>::iterator iterEnd = m_PlayBackTaskList.end();

		for (; iterBegin != iterEnd; )
		{
			_tagPlayBackCmdBase *pTemp = *iterBegin;
			if (GetPlayState() != E_PLAY_BACK_STATE_OVER)
			{
				switch (pTemp->GetCommandType())
				{
				case E_PLAY_BACK_CMD_SPEED_CTRL:
				{
					RealOnSpeedCtrl((_tagPlayBackSpeedCtrl*)pTemp);
				}
				break;
				case E_PLAY_BACK_CMD_DRAG_CTRL:
				{
					RealOnDragCtrl((_tagPlayBackDragCtrl*)pTemp);
				}
				break;
				case E_PLAY_BACK_CMD_PAUSE:
				{
					RealOnPauseCtrl((_tagPlayBackPauseCtrl*)pTemp);
				}
				break;
				case E_PLAY_BACK_CMD_RESUME:
				{
					RealOnResumeCtrl((_tagPlayBackResumeCtrl*)pTemp);
				}
				break;
				case E_PLAY_BACK_CMD_STOP:
				{
					RealOnStopCtrl((_tagPlayBackStopCtrl*)pTemp);
				}
				break;
				default:
					break;
				}
			}
			iterBegin = m_PlayBackTaskList.erase(iterBegin);
			delete pTemp;
		}

	}
 
}

E_PLAY_BACK_ERROR   CPlayBackFfmpeg_SYCloud::RealOnSpeedCtrl(_tagPlayBackSpeedCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_OK;
	SetSpeed(pCtrlInfo->nSpeed);
	 
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_SYCloud::RealOnDragCtrl(_tagPlayBackDragCtrl  *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	if (pCtrlInfo->GetCommandType() == E_PLAY_BACK_CMD_DRAG_CTRL&&m_nInputVideoStreamIndex >= 0)
	{
		int nSec = ((_tagPlayBackDragCtrl*)pCtrlInfo)->nSecOffSet;

		AVStream *pStream = m_pInPutFmtCtx->streams[m_nInputVideoStreamIndex];
		int64_t timeValue = pStream->time_base.den*nSec + pStream->start_time;
		m_bDragForKeyFrame = true;
		av_seek_frame(m_pInPutFmtCtx, m_nInputVideoStreamIndex, timeValue, AVSEEK_FLAG_BACKWARD);
	}
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_SYCloud::RealOnPauseCtrl(_tagPlayBackPauseCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_ePlayState = E_PLAY_BACK_STATE_PAUSEING;
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_SYCloud::RealOnResumeCtrl(_tagPlayBackResumeCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_SYCloud::RealOnStopCtrl(_tagPlayBackStopCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_bQuitThread = true;
	 
	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}