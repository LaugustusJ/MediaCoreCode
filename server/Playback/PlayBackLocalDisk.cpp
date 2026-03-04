#include "PlayBackLocalDisk.h"
#include "pthread.h"

CPlayBackFfmpeg_LocalDisk::CPlayBackFfmpeg_LocalDisk(_tagPlayBackStart *pStartInfo)
{
	 
	avformat_network_init();
	av_log_set_level(AV_LOG_ERROR);

	pthread_mutex_init(&m_hPThread_mutex, NULL);
	pthread_cond_init(&m_hPThread_cond, NULL);
}


CPlayBackFfmpeg_LocalDisk::~CPlayBackFfmpeg_LocalDisk()
{
	pthread_mutex_destroy(&m_hPThread_mutex);
	pthread_cond_destroy(&m_hPThread_cond);
}
void  CPlayBackFfmpeg_LocalDisk::DealTaskList()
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
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_LocalDisk::OnSpeedCtrl(_tagPlayBackSpeedCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	if (pCtrlInfo->nSpeed == 0)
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
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_LocalDisk::OnDragCtrl(_tagPlayBackDragCtrl  *pCtrlInfo)
{
	if (m_nDurSeconds == 0)
	{
		return E_PLAY_BACK_ERROR_FILE_DURATION_ERROR;
	}
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_OK;
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	if (pCtrlInfo->nSecOffSet < 1 || pCtrlInfo->nSecOffSet >= m_nDurSeconds)
	{
		return E_PLAY_BACK_ERROR_INVALID_PARAM;
	}
	_tagPlayBackDragCtrl *pCtrlNew = new _tagPlayBackDragCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_LocalDisk::OnPauseCtrl(_tagPlayBackPauseCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	_tagPlayBackPauseCtrl *pCtrlNew = new _tagPlayBackPauseCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_LocalDisk::OnResumeCtrl(_tagPlayBackResumeCtrl *pCtrlInfo)
{
	MutexProxy proxy(m_MutexForProperty);
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	_tagPlayBackResumeCtrl *pCtrlNew = new _tagPlayBackResumeCtrl;
	*pCtrlNew = *pCtrlInfo;
	AddPlayBackCmdTask(pCtrlNew);
	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_LocalDisk::OnStopCtrl(_tagPlayBackStopCtrl *pCtrlInfo)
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
E_PLAY_BACK_ERROR  CPlayBackFfmpeg_LocalDisk::OnStartCtrl(_tagPlayBackStart *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	if (m_ePlayState == E_PLAY_BACK_STATE_UNSTART)
	{
		eRet = OpenReadFile();
		if (!SUCC_PLAY_BACK(eRet))
		{
			return eRet;
		}

		int nRet = pthread_create(&m_hPThread, NULL, ReadThread, this);
		m_SemaPhore.wait();
		if (g_nUseMediaKitStreamID > 0)
		{
			int nWaitCount = 0;
			while (m_sStreamIDInMediaKit.length() <= 0 && nWaitCount <= 50)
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
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_LocalDisk::RealOnSpeedCtrl(_tagPlayBackSpeedCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_OK;
	SetSpeed(pCtrlInfo->nSpeed);

	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_LocalDisk::RealOnDragCtrl(_tagPlayBackDragCtrl  *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	if (pCtrlInfo->GetCommandType() == E_PLAY_BACK_CMD_DRAG_CTRL && m_nInputVideoStreamIndex >= 0)
	{
		int nSec = ((_tagPlayBackDragCtrl*)pCtrlInfo)->nSecOffSet;

		AVStream *pStream = m_pInPutFmtCtx->streams[m_nInputVideoStreamIndex];
		int64_t timeValue = pStream->time_base.den*nSec + pStream->start_time;
		m_bDragForKeyFrame = true;
		av_seek_frame(m_pInPutFmtCtx, m_nInputVideoStreamIndex, timeValue, AVSEEK_FLAG_BACKWARD);
	}
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_LocalDisk::RealOnPauseCtrl(_tagPlayBackPauseCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_ePlayState = E_PLAY_BACK_STATE_PAUSEING;
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_LocalDisk::RealOnResumeCtrl(_tagPlayBackResumeCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_ePlayState = E_PLAY_BACK_STATE_PLAYING;
	return eRet;
}
E_PLAY_BACK_ERROR   CPlayBackFfmpeg_LocalDisk::RealOnStopCtrl(_tagPlayBackStopCtrl *pCtrlInfo)
{
	E_PLAY_BACK_ERROR eRet = E_PLAY_BACK_ERROR_NOTIMPL;
	m_bQuitThread = true;

	eRet = E_PLAY_BACK_ERROR_OK;
	return eRet;
}

void*   CPlayBackFfmpeg_LocalDisk::ReadThread(void *pParam)
{
	CPlayBackFfmpeg_LocalDisk *pEntity = (CPlayBackFfmpeg_LocalDisk*)pParam;
	void* pRet = pEntity->RealReadThread();
	return pRet;
}

void CPlayBackFfmpeg_LocalDisk::InitAvBsfFilter(AVCodecID eType)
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
	else InfoL << "InitAvBsfFilter ret ok" << eType;
}

int CPlayBackFfmpeg_LocalDisk::AvBsfFilter(const AVBitStreamFilter *filter, AVPacket *pPacket, const AVCodecParameters *src,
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
#ifdef WIN32
int SleepUs(int nMicroseconds)
{
	nMicroseconds += 500;
	nMicroseconds = nMicroseconds / 1000;
	static  HANDLE  hWaitEvent = INVALID_HANDLE_VALUE;
	if (hWaitEvent == INVALID_HANDLE_VALUE)
		hWaitEvent = CreateEvent(NULL, true, false, "");
	WaitForSingleObject(hWaitEvent, nMicroseconds);
	//SleepEx(nMicroseconds / 1000, FALSE);
	return 0;
}
#else
int SleepUs(int nMicroseconds)
{
	if (nMicroseconds <= 0)
		return 0;
	nMicroseconds += 500;
	struct timeval tv;

	tv.tv_sec = nMicroseconds / 1000000;
	tv.tv_usec = nMicroseconds % 1000000;

	while (1)
	{
		select(0, NULL, NULL, NULL, &tv);
#ifndef _APPLE__
		if (0 == tv.tv_sec && 0 == tv.tv_usec)
#endif
			break;
	}

	return 0;
}
#endif 

void CPlayBackFfmpeg_LocalDisk::SleepBySpeed(int nSlideMS)
{
	int nWaitTime = 40 * 1000;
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
void*  CPlayBackFfmpeg_LocalDisk::RealReadThread()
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
		if (ShouldQuitThread())
			break;
		DealTaskList();
		if (m_bQuitThread)
			break;
		if (m_ePlayState == E_PLAY_BACK_STATE_PAUSEING)
		{
			//记录当前时间 
			usleep(10 * 1000);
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
				pts_time = pkt.dts = pkt.pts = m_nTotalVideoFrameCount * 1000 / m_MediaVInfo.m_nFrameRate;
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
			if (!m_bDragForKeyFrame)
				OnReadAudio(pkt.data, pkt.size, pts_time);
		}
 
		av_packet_unref(&pkt);
	}
end:
	if (m_pInPutFmtCtx)
		avformat_close_input(&m_pInPutFmtCtx);
	m_pInPutFmtCtx = NULL;
	if (ret < 0 && ret != AVERROR_EOF)
	{
		//Write_Log(LOGINFO, "Error occurred.\n");

	}
	m_bIsRunning = false;
	pthread_join(m_hPThread, NULL);
	OnReadFileOver();
	DealTaskList();
	return NULL;
}
E_PLAY_BACK_ERROR CPlayBackFfmpeg_LocalDisk::ExePlayBackCommand(_tagPlayBackCmdBase*pCmd)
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
#include "BitVector.hh"
static void  analyze_seq_parameter_set_data(unsigned& num_units_in_tick, unsigned& time_scale, unsigned& fixed_frame_rate_flag) {
	num_units_in_tick = time_scale = fixed_frame_rate_flag = 0; // default values

																// Begin by making a copy of the NAL unit data, removing any 'emulation prevention' bytes:
	unsigned char  sps[512];
	unsigned spsSize;
	//removeEmulationBytes(sps, sizeof sps, spsSize);

	BitVector bv(sps, 0, 8 * spsSize);

	bv.skipBits(8); // forbidden_zero_bit; nal_ref_idc; nal_unit_type
	unsigned profile_idc = bv.getBits(8);
	//TODO LOG DEBUG_PRINT(profile_idc);
	unsigned constraint_setN_flag = bv.getBits(8); // also "reserved_zero_2bits" at end
	//TODO LOG DEBUG_PRINT(constraint_setN_flag);
	unsigned level_idc = bv.getBits(8);
	//TODO LOG DEBUG_PRINT(level_idc);
	unsigned seq_parameter_set_id = bv.get_expGolomb();
	//TODO LOG DEBUG_PRINT(seq_parameter_set_id);
	if (profile_idc == 100 || profile_idc == 110 || profile_idc == 122 || profile_idc == 244 || profile_idc == 44 || profile_idc == 83 || profile_idc == 86 || profile_idc == 118 || profile_idc == 128) {
		//TODO LOG DEBUG_TAB;
		unsigned chroma_format_idc = bv.get_expGolomb();
		//TODO LOG DEBUG_PRINT(chroma_format_idc);
		if (chroma_format_idc == 3) {
			//TODO LOG DEBUG_TAB;
			//TODO LOG  separate_colour_plane_flag = bv.get1BitBoolean();
			bv.get1BitBoolean();
			//TODO LOG DEBUG_PRINT(separate_colour_plane_flag);
		}
		(void)bv.get_expGolomb(); // bit_depth_luma_minus8
		(void)bv.get_expGolomb(); // bit_depth_chroma_minus8
		bv.skipBits(1); // qpprime_y_zero_transform_bypass_flag
		unsigned seq_scaling_matrix_present_flag = bv.get1Bit();
		//TODO LOG DEBUG_PRINT(seq_scaling_matrix_present_flag);
		if (seq_scaling_matrix_present_flag) {
			for (int i = 0; i < ((chroma_format_idc != 3) ? 8 : 12); ++i) {
				//TODO LOG DEBUG_TAB;
				//TODO LOG DEBUG_PRINT(i);
				unsigned seq_scaling_list_present_flag = bv.get1Bit();
				//TODO LOG DEBUG_PRINT(seq_scaling_list_present_flag);
				if (seq_scaling_list_present_flag) {
					//TODO LOG DEBUG_TAB;
					unsigned sizeOfScalingList = i < 6 ? 16 : 64;
					unsigned lastScale = 8;
					unsigned nextScale = 8;
					for (unsigned j = 0; j < sizeOfScalingList; ++j) {
						//TODO LOG DEBUG_TAB;
						//TODO LOG DEBUG_PRINT(j);
						//TODO LOG DEBUG_PRINT(nextScale);
						if (nextScale != 0) {
							//TODO LOG DEBUG_TAB;
							unsigned delta_scale = bv.get_expGolomb();
							//TODO LOG DEBUG_PRINT(delta_scale);
							nextScale = (lastScale + delta_scale + 256) % 256;
						}
						lastScale = (nextScale == 0) ? lastScale : nextScale;
						//TODO LOG DEBUG_PRINT(lastScale);
					}
				}
			}
		}
	}
	unsigned log2_max_frame_num_minus4 = bv.get_expGolomb();
	//TODO LOG DEBUG_PRINT(log2_max_frame_num_minus4);
	unsigned	log2_max_frame_num = log2_max_frame_num_minus4 + 4;
	unsigned pic_order_cnt_type = bv.get_expGolomb();
	//TODO LOG DEBUG_PRINT(pic_order_cnt_type);
	if (pic_order_cnt_type == 0) {
		//TODO LOG DEBUG_TAB;
		unsigned log2_max_pic_order_cnt_lsb_minus4 = bv.get_expGolomb();
		//TODO LOG DEBUG_PRINT(log2_max_pic_order_cnt_lsb_minus4);
	}
	else if (pic_order_cnt_type == 1) {
		//TODO LOG DEBUG_TAB;
		bv.skipBits(1); // delta_pic_order_always_zero_flag
		(void)bv.get_expGolomb(); // offset_for_non_ref_pic
		(void)bv.get_expGolomb(); // offset_for_top_to_bottom_field
		unsigned num_ref_frames_in_pic_order_cnt_cycle = bv.get_expGolomb();
		//TODO LOG DEBUG_PRINT(num_ref_frames_in_pic_order_cnt_cycle);
		for (unsigned i = 0; i < num_ref_frames_in_pic_order_cnt_cycle; ++i) {
			(void)bv.get_expGolomb(); // offset_for_ref_frame[i]
		}
	}
	unsigned max_num_ref_frames = bv.get_expGolomb();
	//TODO LOG DEBUG_PRINT(max_num_ref_frames);
	unsigned gaps_in_frame_num_value_allowed_flag = bv.get1Bit();
	//TODO LOG DEBUG_PRINT(gaps_in_frame_num_value_allowed_flag);
	unsigned pic_width_in_mbs_minus1 = bv.get_expGolomb();
	//TODO LOG DEBUG_PRINT(pic_width_in_mbs_minus1);
	unsigned pic_height_in_map_units_minus1 = bv.get_expGolomb();
	//TODO LOG DEBUG_PRINT(pic_height_in_map_units_minus1);
	Boolean frame_mbs_only_flag = bv.get1BitBoolean();
	//TODO LOG DEBUG_PRINT(frame_mbs_only_flag);
	if (!frame_mbs_only_flag) {
		bv.skipBits(1); // mb_adaptive_frame_field_flag
	}
	bv.skipBits(1); // direct_8x8_inference_flag
	unsigned frame_cropping_flag = bv.get1Bit();
	//TODO LOG DEBUG_PRINT(frame_cropping_flag);
	if (frame_cropping_flag) {
		(void)bv.get_expGolomb(); // frame_crop_left_offset
		(void)bv.get_expGolomb(); // frame_crop_right_offset
		(void)bv.get_expGolomb(); // frame_crop_top_offset
		(void)bv.get_expGolomb(); // frame_crop_bottom_offset
	}
	unsigned vui_parameters_present_flag = bv.get1Bit();
	//TODO LOG DEBUG_PRINT(vui_parameters_present_flag);
	if (vui_parameters_present_flag) {
		//TODO LOG DEBUG_TAB;
		//analyze_vui_parameters(bv, num_units_in_tick, time_scale, fixed_frame_rate_flag);
	}
}

E_PLAY_BACK_ERROR    CPlayBackFfmpeg_LocalDisk::OpenReadFile()
{
	if (m_pInPutFmtCtx)
		return E_PLAY_BACK_ERROR_OK;
repeat:
	int nRet = 0;
	long long start_time = 0;
	std::string sUrlTmp = m_strMediaUrl;
	std::transform(sUrlTmp.begin(), sUrlTmp.end(), sUrlTmp.begin(), ::toupper);
	int nPos = sUrlTmp.find_last_of(".", 0);
	std::string sUrlType_Suffix = sUrlTmp.substr(nPos + 1);
	nPos = sUrlTmp.find_first_of(":", 0);
	std::string sUrlType_prefix = sUrlTmp.substr(nPos + 1);

	m_bIsRunning = true;
	AVPacket pkt;
	int ret, i;
	int videoindex = -1;
	int frame_index = 0;
	if (sUrlType_Suffix == "FLV")
	{
		if (sUrlType_prefix == "WS")
		{

		}
		else if (sUrlType_prefix == "HTTP" || sUrlType_prefix == "HTTPS")
		{

		}
	}
	else if (sUrlType_Suffix == "MP4")
	{
		if (sUrlType_prefix == "HTTP" || sUrlType_prefix == "HTTPS")
		{

		}
		else if (sUrlType_prefix == "WS")
		{

		}
	}
	else if (sUrlType_Suffix == "M3U8")
	{
		if (sUrlType_prefix == "HTTP" || sUrlType_prefix == "HTTPS")
		{

		}
		else if (sUrlType_prefix == "WS")
		{

		}
	}
	else if (sUrlType_Suffix == "TS")
	{
		if (sUrlType_prefix == "HTTP" || sUrlType_prefix == "HTTPS")
		{

		}
		else if (sUrlType_prefix == "WS")
		{

		}
	}
	if (sUrlTmp.find("RTSP")==0)
	{
		av_dict_set(&m_pOpts, "rtsp_transport", "tcp", 0);
		av_dict_set(&m_pOpts, "stimeout", "7000000", 0);

	}
	else if (sUrlType_prefix == "RTMP")
	{

	}
	av_dict_set(&m_pOpts, "con_timeout", "7000000", 0); //  
	InfoL << "will ffmpeg open file " << m_strMediaUrl.c_str();
	if ((nRet = avformat_open_input(&m_pInPutFmtCtx, m_strMediaUrl.c_str(), NULL, &m_pOpts)) < 0) //  
	{
		//发出一个通知 由上层去调用重新开始录制
		InfoL << "  ffmpeg open file error " << nRet;
		return E_PLAY_BACK_ERROR_FILE_OPEN_ERROR;
	}

	if ((nRet = avformat_find_stream_info(m_pInPutFmtCtx, 0)) < 0)
	{
		//发出一个通知 由上层去调用重新开始录制
		return E_PLAY_BACK_ERROR_FIND_MEDIA_INFO;
	}
	else
	{
		m_nDurSeconds = m_pInPutFmtCtx->duration / 1000000;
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
				if (m_pInPutFmtCtx->streams[i]->r_frame_rate.num > 0 && m_pInPutFmtCtx->streams[i]->r_frame_rate.den)
				{
					m_MediaVInfo.m_nFrameRate = m_pInPutFmtCtx->streams[i]->r_frame_rate.num / m_pInPutFmtCtx->streams[i]->r_frame_rate.den;
				}
				else if (m_pInPutFmtCtx->streams[i]->avg_frame_rate.num > 0 && m_pInPutFmtCtx->streams[i]->avg_frame_rate.den)
				{
					m_MediaVInfo.m_nFrameRate = m_pInPutFmtCtx->streams[i]->avg_frame_rate.num / m_pInPutFmtCtx->streams[i]->avg_frame_rate.den;

				}
				else
					m_MediaVInfo.m_nFrameRate = 25;
				char *pCodec = "";
				if (enc->codec_id == AV_CODEC_ID_H264)
				{
					m_MediaVInfo.m_eVSubType = E_MEDIA_FARME_SUB_TYPE_H264;
					pCodec = "h264";
				}
				if (enc->codec_id == AV_CODEC_ID_HEVC)
				{
					m_MediaVInfo.m_eVSubType = E_MEDIA_FARME_SUB_TYPE_H265;
					pCodec = "h265";

				}
				SetVMediaInfo(m_MediaVInfo);
				InitAvBsfFilter(enc->codec_id);	
				InfoL << "file " << m_strMediaUrl.c_str() << " video stream index " << m_nInputVideoStreamIndex<< " type "<< enc->codec_id << " " << pCodec;
			}
			else if (AVMEDIA_TYPE_AUDIO == enc->codec_type && m_nInputAudioStreamIndex < 0)
			{
				m_nInputAudioStreamIndex = i;
				m_pInStreamA = m_pInPutFmtCtx->streams[i];
				m_MediaAInfo.m_nChannel = enc->channels;
				m_MediaAInfo.m_nSample = enc->sample_rate;
				m_MediaAInfo.m_nSampleBit = enc->bits_per_raw_sample;
				char *pCodec = "";
				if (enc->codec_id == AV_CODEC_ID_AAC)
				{
					m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_AAC;
					pCodec = "aac";
				}
				if (enc->codec_id == AV_CODEC_ID_PCM_ALAW)
				{
					m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_PCMA;
					pCodec = "pcma";
				}
				if (enc->codec_id == AV_CODEC_ID_PCM_MULAW)
				{
					m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_PCMU;
					pCodec = "pcmu";
				}
				if (enc->codec_id == AV_CODEC_ID_PCM_DVD)
				{
					m_MediaAInfo.m_eASubType = E_MEDIA_FARME_SUB_TYPE_PCM;
					pCodec = "pcm";
				}
				InfoL << "file " << m_strMediaUrl.c_str() << " audio  stream index " << m_nInputVideoStreamIndex << " type " << enc->codec_id << " " << pCodec;

				SetAMediaInfo(m_MediaAInfo);
			}
		}
		//m_pInPutFmtCtx->streams[m_nInputVideoStreamIndex]->codec->extradata;
		//OC_LOG_OUT(OC_LOG_LEVEL_INFO, "    ffmpeg find stream  %s  succ  ret %d ", m_sReadUrl.c_str(), nRet);
		;
	}
	return E_PLAY_BACK_ERROR_OK;
}
