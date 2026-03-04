 
#include "PlayBackBase.h"
#include "PlayBackManger.h"
#define MAX_V_PS_MUXER_BUF_SIZE 1024 * 1024 * 3
#define MAX_A_PS_MUXER_BUF_SIZE 1024*160
static int g_nInternalMediaSockTCP = -1;
  int g_nUseMediaKitStreamID = -1;
static int g_usLocalMediaSvrPort = -1;
#include "PlayBackLocalDisk.h"
#include "PlayBackSYCloud.h"
#include "./bits.h"
CPlayBackEntityBase::CPlayBackEntityBase(_tagPlayBackStart *pStartInfo)
{
	m_psmuxer = NULL;
	m_pVideoPsMuxBuffer = new unsigned char[MAX_V_PS_MUXER_BUF_SIZE];
	m_pAudioPsMuxBuffer = new unsigned char[MAX_A_PS_MUXER_BUF_SIZE];
	timeval  timeNow;
	 gettimeofday(&timeNow, NULL);
	 m_llPlayOverTime = 0;
	CPlayBackManger::Instance()-> RegistPlayBackEntity(this);
	if (g_nInternalMediaSockTCP == -1)
	{
		g_nInternalMediaSockTCP = atoi(mINI::Instance()[PlayBack::kUseTcpToMediaKit].c_str());
	}
	if (g_nInternalMediaSockTCP == 0)
		m_SocketToLocalMediaKit = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	else
	{
		m_SocketToLocalMediaKit = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	}
	if (g_usLocalMediaSvrPort == -1)
	{
		g_usLocalMediaSvrPort = atoi(mINI::Instance()[RtpProxy::kPort].c_str());
	}
	if (g_usLocalMediaSvrPort <= 0 || g_usLocalMediaSvrPort >= 65535)
		g_usLocalMediaSvrPort = 10000;

	if (g_nUseMediaKitStreamID == -1)
	{
		g_nUseMediaKitStreamID = atoi(mINI::Instance()[PlayBack::kUseMediaKitStreamID].c_str());

	}


	int nSndBufSize = 1024 * 1024 * 3;
	if (m_SocketToLocalMediaKit > 0)
	{
		setsockopt(m_SocketToLocalMediaKit, SOL_SOCKET, SO_SNDBUF, (const char*)&nSndBufSize, sizeof(int));
#ifdef WIN32
		sockaddr_in server_address;
		server_address.sin_family = AF_INET;
		server_address.sin_port = htons(8889);
		inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
		int nRetBind = ::bind(m_SocketToLocalMediaKit, (sockaddr*)&server_address, sizeof(server_address));
#endif
	}
	if (g_nUseMediaKitStreamID)
	{
			NoticeCenter::Instance().addListener(this, Broadcast::kBroadcastMediaChanged, [this](BroadcastMediaChangedArgs)
			{
				std::string sStereamID = "";//TODO sender.getOriginId();
				m_sStreamIDInMediaKit = sender.getId();
				std::string sScheme = sender.getSchema();
				std::string sApp = sender.getApp();
				std::string sVhost = sender.getVhost();
				if (sScheme == "rtmp"&&bRegist)
				{
					/*TODO LOG */
				}
			}
			);
	}
	
	if(pStartInfo)
		SetBaseInfo(*pStartInfo);
}

CPlayBackEntityBase::~CPlayBackEntityBase()
{
	if (g_nUseMediaKitStreamID)
	{
		NoticeCenter::Instance().delListener(this, Broadcast::kBroadcastMediaChanged);
	}
	OnPlayStoped();
	if (m_psmuxer) {
		ps_muxer_destroy(m_psmuxer);
		m_psmuxer = NULL;
	}
}
 
void   CPlayBackEntityBase::SetBaseInfo(_tagPlayBackStart startInfo)
{
	m_PlayStartInfo = startInfo;
	m_ePlayBackType = startInfo.m_ePlayType;
	m_strMediaUrl = startInfo.m_mediaUrl;
	m_unSSRC = HexStrToInt(startInfo.m_ssrc);
	m_strPlayBackSessionID = startInfo.m_urlStream;
	SetSpeed( startInfo.m_nSpeed);
	m_strBeginTime = startInfo.m_startTime;
	m_strEndTime = startInfo.m_endTime;
}
void CPlayBackEntityBase::SetSpeed(int nSpeed)
{

	if (nSpeed == 0)
		m_nCurSpeed = 1;
	else if (nSpeed == 1)
		m_nCurSpeed = 2;
	else if (nSpeed == 2)
		m_nCurSpeed = 4;
	else if (nSpeed == 3)
		m_nCurSpeed = 8;
	else if (nSpeed == 4)
		m_nCurSpeed = 16;
	else if (nSpeed == 5)
		m_nCurSpeed = -2;
	else if (nSpeed == 6)
		m_nCurSpeed = -4;
	else if (nSpeed == 7)
		m_nCurSpeed = -8;
	else
	{
		m_nCurSpeed = 1;
	}
}
CPlayBackEntityBase *CPlayBackEntityBase::CreatePlayBackEntityByType(  E_STORAGE_SPACE_TYPE type)
{
	if (type == E_STORAGE_SPACE_TYPE_LOCAL_DISK)
	{
		return new  CPlayBackFfmpeg_LocalDisk();
	}
	else if(type == E_STORAGE_SPACE_TYPE_SU_YAN_CLOUD)
	{
		return new CPlayBackFfmpeg_LocalDisk();
	}
	return NULL;
}
void CPlayBackEntityBase::OnHeartPulse()
{
	if (m_ePlayState == E_PLAY_BACK_STATE_OVER)
	{
		timeval  timeNow;
		gettimeofday(&timeNow, NULL);
		if(timeNow.tv_sec- m_llPlayOverTime>=10)
			delete this;
	}
}
void  CPlayBackEntityBase::OnPlayStoped()
{
	CPlayBackManger::Instance()->UnRegistPlayBackEntity(this);
}
void CPlayBackEntityBase::ReleaseSource()
{
	if (m_SocketToLocalMediaKit != -1)
	{
#ifdef WIN32
		closesocket(m_SocketToLocalMediaKit);
#else
		close(m_SocketToLocalMediaKit);
#endif
	}
	SAFE_DELETE_ARRAY(m_pAudioPsMuxBuffer);
	SAFE_DELETE_ARRAY(m_pVideoPsMuxBuffer);
	m_pAudioPsMuxBuffer = NULL;
	m_pVideoPsMuxBuffer = NULL;

	m_SocketToLocalMediaKit = -1;
}
std::string CPlayBackEntityBase::GetPlayBackSessionID()
{
	if (g_nUseMediaKitStreamID)
		return m_sStreamIDInMediaKit;
	else
		return m_strPlayBackSessionID;
}
std::string CPlayBackEntityBase::GetPlayBackSSRC()
{
	return m_PlayStartInfo.m_ssrc;
}
E_PLAY_BACK_ERROR CPlayBackEntityBase::Initialize(void *, int nSize)
{
	return E_PLAY_BACK_ERROR_NOTIMPL;
}
 E_PLAY_BACK_ERROR CPlayBackEntityBase::ExePlayBackCommand(_tagPlayBackCmdBase* )
{
	 MutexProxy proxy(m_MutexForProperty);
	 return E_PLAY_BACK_ERROR_NOTIMPL;
}
 E_PLAY_BACK_ERROR CPlayBackEntityBase::SetVMediaInfo(V_MEDIA_BASEINFO info)
 {
	 m_MediaVInfo = info;
	 m_PsMuxer.SetVType(m_MediaVInfo.m_eVSubType);
	 return E_PLAY_BACK_ERROR_OK;
 }
 E_PLAY_BACK_ERROR CPlayBackEntityBase::SetAMediaInfo(A_MEDIA_BASEINFO info)
 {
	 m_MediaAInfo = info;
	 m_PsMuxer.SetAType(m_MediaAInfo.m_eASubType);

	 return E_PLAY_BACK_ERROR_OK;
 }
 static int gb28181_make_rtp_header(char *pData, int seqNum, int64_t timestamp, int ssrc, int isEnd)
 {

	 bits_buffer_t  	bitsBuffer;
	 bitsBuffer.i_size = RTP_HDR_LEN;
	 bitsBuffer.i_data = 0;
	 bitsBuffer.i_mask = 0x80;
	 bitsBuffer.p_data = (unsigned char *)(pData);
	 memset(bitsBuffer.p_data, 0, RTP_HDR_LEN);
	 bits_write(&bitsBuffer, 2, 2);	    /*version*/
	 bits_write(&bitsBuffer, 1, 0);		/*P*/
	 bits_write(&bitsBuffer, 1, 0);		/*X*/

	 bits_write(&bitsBuffer, 4, 0);		 
	 bits_write(&bitsBuffer, 1, isEnd);			 
	 bits_write(&bitsBuffer, 7, 96); 		 
	 bits_write(&bitsBuffer, 16, seqNum); 			 
	 bits_write(&bitsBuffer, 32, timestamp);		 
	 bits_write(&bitsBuffer, 32, ssrc);			 
	 return 0;
 }
 static 	int single_packet_max_length = 1350;

 void CPlayBackEntityBase::OnReadVideo(  bool bKeyFrame, unsigned char *pData, int nSize,   long long ullTime)
 {
	 if (ullTime < 0)
		 return;
	
	 if (m_ullFirstInputTime == 0)
	 {
		 m_ullFirstInputTime = ullTime;
		 m_ullPrevInputTime = ullTime;
		 m_ullCurPSTime = 0;
	 }
	 else {
		 if (ullTime <= m_ullPrevInputTime)
			 ullTime = m_ullPrevInputTime + 40;
		 m_ullCurPSTime += (ullTime-m_ullPrevInputTime   ) * 90;
	 }
	 m_ullPrevInputTime = ullTime;
	 m_ullPrevPSTime = m_ullCurPSTime;
	 int nDestLen = MAX_V_PS_MUXER_BUF_SIZE;
	 int nRet = -1;
	 if (bKeyFrame)
		 nRet = m_PsMuxer.Packet_I_frame((const char *)pData, nSize,(char*) m_pVideoPsMuxBuffer , nDestLen,m_ullCurPSTime);
	 else
		 nRet = m_PsMuxer.Packet_P_frame((const char *)pData, nSize, (char*)m_pVideoPsMuxBuffer , nDestLen,m_ullCurPSTime);
	 unsigned int usTime = m_uCurRTPTime;
	 if (nRet == PS_Error_OK)
	 {
		 OnPsData(m_pVideoPsMuxBuffer, nDestLen);
	 }
	 m_uCurRTPTime = m_ullCurPSTime;// m_nVFrameTotalReadCount * 90000 / m_MediaVInfo.m_nFrameRate;
	 m_nVFrameTotalReadCount++;
 }
 void CPlayBackEntityBase::OnReadAudio(  unsigned char *pData, int nSize,   long long ullTime)
 {
	 if (m_PsMuxer.GetAType() == E_MEDIA_FARME_SUB_TYPE_UNKNOWN)
		 return;
	 m_nAFrameTotalReadCount++; 
	 if (ullTime < 0)
		 return;
	 if (m_nVFrameTotalReadCount <= 0)
		 return;
	 int nDestLen = MAX_A_PS_MUXER_BUF_SIZE;
	 if (m_ePlayBackType == E_PLAY_TYPE_PLAY_BACK)
	 {
		 if (m_nCurSpeed > 0)
		 {
			 if (m_nAFrameTotalReadCount%m_nCurSpeed != 0)
				 return;

			 int nRet = -1;
			 nRet = m_PsMuxer.Packet_Audio_frame((const char *)pData, nSize, (char*)m_pAudioPsMuxBuffer, nDestLen, m_ullCurPSTime);
			 if (nRet == PS_Error_OK)
			 {
				 OnPsData(m_pAudioPsMuxBuffer, nDestLen);
			 }
		 }
		 else
		 {
			 int nRet = -1;
			 nRet = m_PsMuxer.Packet_Audio_frame((const char *)pData, nSize, (char*)m_pAudioPsMuxBuffer, nDestLen, m_ullCurPSTime);
			 if (nRet == PS_Error_OK)
			 {
				 OnPsData(m_pAudioPsMuxBuffer, nDestLen);
			 }
			 int nCount = abs(m_nCurSpeed);
			 for (int i = 1; i < nCount; i++)
			 {
				 int nRet = -1;
				 nRet = m_PsMuxer.Packet_Audio_frame((const char *)pData, nSize, (char*)m_pAudioPsMuxBuffer, nDestLen, m_ullCurPSTime);
				 if (nRet == PS_Error_OK)
				 {
					 OnPsData(m_pAudioPsMuxBuffer, nDestLen);
				 }
			 }
		 }
	 }
	 else if (m_ePlayBackType == E_PLAY_TYPE_DOWNLOAD)
	 {
		 int nRet = -1;
		 nRet = m_PsMuxer.Packet_Audio_frame((const char *)pData, nSize, (char*)m_pAudioPsMuxBuffer, nDestLen, m_ullCurPSTime);
		 if (nRet == PS_Error_OK)
		 {
			 OnPsData(m_pAudioPsMuxBuffer, nDestLen);
		 }
	 }
 


 
 }
 void CPlayBackEntityBase::OnPsData(unsigned char *pData, int nSize)
 {
	/* static FILE *pFile = fopen("1234.ps", "wb");
	 if (pFile)
	 {
		 fwrite(pData, nSize, 1, pFile);
		 fflush(pFile);
	 }*/
	 //Sleep(2000);
	 if (g_usLocalMediaSvrPort)
	 {
		 if (!m_bConToCMICTMedia)
		 {
			 sockaddr_in server_address;
			 server_address.sin_family = AF_INET;
			 server_address.sin_port = htons(g_usLocalMediaSvrPort);
			 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
			 auto connect_status = ::connect(m_SocketToLocalMediaKit, (struct sockaddr *)&server_address, sizeof(server_address));
			 connect_status = connect_status;
			 if (connect_status != -1)
				 m_bConToCMICTMedia = true;
		 }
	 }
	 else
		 m_bConToCMICTMedia = 1;
	 if (!m_bConToCMICTMedia)
	 {
		 return;
	 }



	 int nRtpSendCount = 0;
	 nRtpSendCount = (nSize - 1) / single_packet_max_length + 1;
	 char szRtpBuf[1414];
	 memset(szRtpBuf, 0, sizeof(szRtpBuf));
	 for (int i = 0; i < nRtpSendCount; i++)
	 {
		 gb28181_make_rtp_header(m_szRtpHead, m_uSRtpSeqNo, m_uCurRTPTime, m_unSSRC, (i + 1) == nRtpSendCount ? 1 : 0);
		 m_uSRtpSeqNo++;

		 int writed_count = single_packet_max_length;

		 if ((i + 1)*single_packet_max_length > nSize)
		 {
			 writed_count = nSize - (i* single_packet_max_length);
		 }
		 //���Ӱ����ֽ�
		 int rtp_start_index = 0;
		 unsigned short rtp_packet_length = RTP_HDR_LEN + writed_count;
		 if (g_nInternalMediaSockTCP == 1)
		 {
			 unsigned char packt_length_ary[2];
			 packt_length_ary[0] = (rtp_packet_length >> 8) & 0xff;
			 packt_length_ary[1] = rtp_packet_length & 0xff;
			 memcpy(m_szRtpPacket, packt_length_ary, 2);
			 rtp_start_index = 2;
		 }
		 memcpy(m_szRtpPacket + rtp_start_index, m_szRtpHead, RTP_HDR_LEN);
		 memcpy(m_szRtpPacket + rtp_start_index + RTP_HDR_LEN, pData + (i* single_packet_max_length), writed_count);
		 SendRtpPacket(m_szRtpPacket, rtp_start_index + RTP_HDR_LEN + writed_count);
	 }
 }
 void CPlayBackEntityBase::SendRtpPacket(const char * data, int length)
 {
	 /* 
	 这是一段测试代码  用来测试项目中不规范的RTP/PS包
	 */
	 if (0)
	 {
		 FILE *pFileRtp = fopen("D:\\2FDCCECB.rtp", "rb");
		 ifstream readLen("D:\\2FDCCECB.txt");
		 char *pData = new char[1500];
		 int nLen = 0;
		 char szLen[12];
		 int nCount = 0;
		 while (readLen.is_open() && !readLen.eof())
		 {

			 readLen.getline(szLen, 12);
			 nLen = atoi(szLen);
			 nLen -= 44;
			 fread(pData, 1, nLen, pFileRtp);
			 data = pData;

			 length = nLen;
			 if (g_nInternalMediaSockTCP == 0)
			 {
				 sockaddr_in server_address;
				 server_address.sin_family = AF_INET;
				 server_address.sin_port = htons(g_usLocalMediaSvrPort);
				 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
				 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
			 }
			 else
			 {
				 ::send(m_SocketToLocalMediaKit, data, length, 0);
			 }
			 nCount++;
			if (nCount % 10 == 0)
			 usleep(100 * 1000);
		 }
	 }
	 if (0)
	 {
		 /*FILE *pFileRtp = fopen("rtp.data", "rb");
		 ifstream readLen("len.txt");
		 char *pData=new char[1500];
		 int nLen = 0;
		 char szLen[12];
		 int nCount = 0;
		 while (readLen.is_open()&&!readLen.eof())
		 {

		 readLen.getline(szLen,12);
		 nLen = atoi(szLen);
		 nLen -= 44;
		 fread(pData, 1, nLen, pFileRtp);
		 data = pData ;

		 length = nLen;
		 if (g_nInternalMediaSockTCP == 0)
		 {
		 sockaddr_in server_address;
		 server_address.sin_family = AF_INET;
		 server_address.sin_port = htons(g_usLocalMediaSvrPort);
		 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
		 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
		 }
		 else
		 {
		 ::send(m_SocketToLocalMediaKit, data, length, 0);
		 }
		 nCount++;
		 // if (nCount % 10 == 0)
		 usleep(1000 * 1000);
		 }*/
		 char *pBuffer = new char[1024 * 1024];
	 t:
		 static int i = 0;
		 if (i == 0)
		 {

			 FILE *pFileRaw = fopen("E:\\share\\2fe3cff0.raw_data", "rb");
			 FILE *pFileRawPS = fopen("E:\\share\\2fe3cff0.ps", "wb");
			 unsigned int unSeqRtp = 0;
			 unsigned short unSize = 0;
			 unsigned short unFirstSeqNo = 0;
			 int nCOunt = 0;
			 if (pFileRaw)
			 {
				 if (1)
				 {
					 int nRead = fread(&unSize, 1, 2, pFileRaw);
					 unSize = ntohs(unSize);
					 int nTotalRead = 2;
					 int nReadHaveRtpHead = fread(pBuffer, 1, unSize, pFileRaw);
					 //if (nReadHaveRtpHead == unSize)
					 int nTimeLast = 0; int nTimeNow = 0;
					 while (nReadHaveRtpHead == unSize&&nReadHaveRtpHead)
					 {


						 fwrite(pBuffer + 12, 1, unSize - 12, pFileRawPS);
						 fflush(pFileRawPS);
						 unsigned int unSSRC = *(unsigned int *)(pBuffer + 8);
						 unSSRC = ntohl(unSSRC);
						 unSSRC = unSSRC;
						 RtpHeader *pHeader = (RtpHeader*)pBuffer;
						 if (pHeader->ext != 0)
						 {
							 int j = 0;
							 fclose(pFileRaw);
							 fclose(pFileRawPS);
							 // goto t;
							 break;
						 }
						 if (pHeader->pt != 96)
						 {

							 int j = 0;
						 }
						 if (nTimeLast == 0)
						 {
							 nTimeLast = nTimeNow = ntohl(pHeader->stamp);
						 }
						 nTotalRead += unSize;
						 unsigned short unseq = *(unsigned short *)(pBuffer + 2);
						 unseq = ntohs(unseq);
						 nCOunt++;
						 if (unseq == 56570)
						 {
							 int j = 0;
						 }
						 if (unSeqRtp == 0)
						 {
							 unSeqRtp = unseq;
							 unFirstSeqNo = unSeqRtp;
						 }
						 else if (unSeqRtp + 1 != unseq)
						 {
							 InfoL << "rtplost pre " << unSeqRtp << " now " << unseq << " count " << nCOunt << "first" << unFirstSeqNo;

							 if (unSeqRtp == 56570)
							 {
								 if (g_nInternalMediaSockTCP == 0)
								 {
									 sockaddr_in server_address;
									 server_address.sin_family = AF_INET;
									 server_address.sin_port = htons(g_usLocalMediaSvrPort);
									 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
									 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
								 }
								 else
								 {
									 unSize = htons(unSize);// ntohs(unSize);
									 ::send(m_SocketToLocalMediaKit, (char*)&unSize, 2, 0);

									 ::send(m_SocketToLocalMediaKit, pBuffer, nReadHaveRtpHead, 0);
								 }

								 nRead = fread(pBuffer, 1, 1024 * 512, pFileRaw);
								 while (nRead > 0)
								 {
									 if (g_nInternalMediaSockTCP == 0)
									 {
										 sockaddr_in server_address;
										 server_address.sin_family = AF_INET;
										 server_address.sin_port = htons(g_usLocalMediaSvrPort);
										 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
										 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
									 }
									 else
									 {


										 ::send(m_SocketToLocalMediaKit, pBuffer, nRead, 0);
									 }
									 std::this_thread::sleep_for(std::chrono::milliseconds(1000));
									 nRead = fread(pBuffer, 1, 1024 * 512, pFileRaw);
								 }
								 sleep(1000000);
							 }


						 }

						 if (g_nInternalMediaSockTCP == 0)
						 {
							 sockaddr_in server_address;
							 server_address.sin_family = AF_INET;
							 server_address.sin_port = htons(g_usLocalMediaSvrPort);
							 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
							 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
						 }
						 else
						 {
							 unSize = htons(unSize);// ntohs(unSize);
							 ::send(m_SocketToLocalMediaKit, (char*)&unSize, 2, 0);

							 ::send(m_SocketToLocalMediaKit, pBuffer, nReadHaveRtpHead, 0);
						 }

						 unSeqRtp = unseq;
						 unSize = 0;
						 nRead = fread(&unSize, 1, 2, pFileRaw);
						 unSize = ntohs(unSize);
						 nTotalRead += nRead;
						 nReadHaveRtpHead = fread(pBuffer, 1, unSize, pFileRaw);
						 pHeader = (RtpHeader*)pBuffer;
						 nTimeNow = pHeader->stamp;
						 nTimeNow = ntohl(pHeader->stamp);
						 int nDiff = (nTimeNow - nTimeLast) / 90;
						 if (nDiff < 1000)
							 std::this_thread::sleep_for(std::chrono::milliseconds(nDiff));
						 nTimeLast = nTimeNow;
					 }
				 }
				 else
				 {
					 int nRead = fread(pBuffer, 1, 1024 * 512, pFileRaw);
					 while (nRead>0)
					 {
						 if (g_nInternalMediaSockTCP == 0)
						 {
							 sockaddr_in server_address;
							 server_address.sin_family = AF_INET;
							 server_address.sin_port = htons(g_usLocalMediaSvrPort);
							 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
							 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
						 }
						 else
						 {


							 ::send(m_SocketToLocalMediaKit, pBuffer, nRead, 0);
						 }
						 sleep(1000);
					 }

				 }
			 }
		 }
		 sleep(1000000);
	 }
	 // 
	 static time_t tineBegin = time(NULL);
	 static int nRtpCount = 0;
	 if (nRtpCount++ % 300 == 0)
	 {
		 if (time(NULL) - tineBegin > 10)
		 {
			 tineBegin = time(NULL);
			// return;
		 }
	 }
	 if (g_nInternalMediaSockTCP == 0)
	 {
		 sockaddr_in server_address;
		 server_address.sin_family = AF_INET;
		 server_address.sin_port = htons(g_usLocalMediaSvrPort);
		 inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
		 ::sendto(m_SocketToLocalMediaKit, data, length, 0, (struct sockaddr *)&server_address, sizeof(server_address));
	 }
	 else
	 {
		 ::send(m_SocketToLocalMediaKit, data, length, 0);
	 }
	 //Sleep(100000);
 }
 void CPlayBackEntityBase::AddPlayBackCmdTask(_tagPlayBackCmdBase*pCmd)
 {
	 if (!pCmd)
		 return;
	 MutexProxy proxy(m_MutexForProperty);
	 if (m_PlayBackTaskList.size() > 0)
	 {
		 list<_tagPlayBackCmdBase*>::iterator iterBegin = m_PlayBackTaskList.begin();
		 list<_tagPlayBackCmdBase*>::iterator iterEnd = m_PlayBackTaskList.end();
 
		 for (;   iterBegin!=iterEnd;  )
		 {
			 _tagPlayBackCmdBase *pTemp = *iterBegin;
			 if (pTemp->GetCommandType() == pCmd->GetCommandType())
			 {
				 iterBegin = m_PlayBackTaskList.erase(iterBegin);
				 delete pTemp;
			 }
			 else
				 iterBegin++;
		 }

	 }
	 
		 m_PlayBackTaskList.push_back(pCmd);
	 
 }
 void CPlayBackEntityBase::OnReadFileOver()
 {
	 
	 timeval  timeNow;
	 gettimeofday(&timeNow, NULL);
	 m_llPlayOverTime = timeNow.tv_sec;
	 m_ePlayState = E_PLAY_BACK_STATE_OVER;
	 ReleaseSource();
	 if (m_ePlayBackType == E_PLAY_TYPE_PLAY_BACK)
		 NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastPlayBackFileOver, m_sStreamIDInMediaKit.length()? m_sStreamIDInMediaKit:m_strPlayBackSessionID);
	 if (m_ePlayBackType == E_PLAY_TYPE_DOWNLOAD)
		 NoticeCenter::Instance().emitEvent(Broadcast::kBroadcastPlayBackFileOver, m_sStreamIDInMediaKit.length()? m_sStreamIDInMediaKit:m_strPlayBackSessionID);

	 m_nCurSpeed = 1;
 }





 bool CPlayBackEntityBase::adts_header(char * const p_adts_header, const int data_length, const int profile, const int sample_rate, const int channels)
 {
	 static const int sampling_frequencies[] = {
		96000,  // 0x0
		88200,  // 0x1
		64000,  // 0x2
		48000,  // 0x3
		44100,  // 0x4
		32000,  // 0x5
		24000,  // 0x6
		22050,  // 0x7
		16000,  // 0x8
		12000,  // 0x9
		11025,  // 0xa
		8000   // 0xb
		// 0xc d e f是保留的
	 };

	 int sampling_frequency_index = 3; // 默认使用48000hz
	 int adtsLen = data_length + 7;

	 int frequencies_size = sizeof(sampling_frequencies) / sizeof(sampling_frequencies[0]);
	 int i = 0;
	 for (i = 0; i < frequencies_size; i++)
	 {
		 if (sampling_frequencies[i] == sample_rate)
		 {
			 sampling_frequency_index = i;
			 break;
		 }
	 }
	 if (i >= frequencies_size)
	 {
		 printf("unsupport samplerate:%d\n", sample_rate);
		 return -1;
	 }

	 p_adts_header[0] = 0xff;         //syncword:0xfff                          高8bits
	 p_adts_header[1] = 0xf0;         //syncword:0xfff                          低4bits
	 p_adts_header[1] |= (0 << 3);    //MPEG Version:0 for MPEG-4,1 for MPEG-2  1bit
	 p_adts_header[1] |= (0 << 1);    //Layer:0                                 2bits
	 p_adts_header[1] |= 1;           //protection absent:1                     1bit

	 p_adts_header[2] = (profile) << 6;            //profile:profile               2bits
	 p_adts_header[2] |= (sampling_frequency_index & 0x0f) << 2; //sampling frequency index:sampling_frequency_index  4bits
	 p_adts_header[2] |= (0 << 1);             //private bit:0                   1bit
	 p_adts_header[2] |= (channels & 0x04) >> 2; //channel configuration:channels  高1bit

	 p_adts_header[3] = (channels & 0x03) << 6; //channel configuration:channels 低2bits
	 p_adts_header[3] |= (0 << 5);               //original：0                1bit
	 p_adts_header[3] |= (0 << 4);               //home：0                    1bit
	 p_adts_header[3] |= (0 << 3);               //copyright id bit：0        1bit
	 p_adts_header[3] |= (0 << 2);               //copyright id start：0      1bit
	 p_adts_header[3] |= ((adtsLen & 0x1800) >> 11);           //frame length：value   高2bits

	 p_adts_header[4] = (uint8_t)((adtsLen & 0x7f8) >> 3);     //frame length:value    中间8bits
	 p_adts_header[5] = (uint8_t)((adtsLen & 0x7) << 5);       //frame length:value    低3bits
	 p_adts_header[5] |= 0x1f;                                 //buffer fullness:0x7ff 高5bits
	 p_adts_header[6] = 0xfc;      //‭11111100‬       //buffer fullness:0x7ff 低6bits
	 // number_of_raw_data_blocks_in_frame：
	 //    表示ADTS帧中有number_of_raw_data_blocks_in_frame + 1个AAC原始帧。
	 return 0;
 }

 void* CPlayBackEntityBase::ps_alloc(void* /*param*/, size_t bytes)
 {
	 char* s_buffer = new char[bytes];
	 memset(s_buffer, 0, bytes);
	 //assert(bytes <= sizeof(s_buffer));
	 return s_buffer;
 }
 void CPlayBackEntityBase::ps_free(void* /*param*/, void* packet)
 {
	 if (packet)
		 delete[] packet;
 }
 int CPlayBackEntityBase::ps_write(void* param, int stream, void* packet, size_t bytes)
 {
	 CPlayBackEntityBase* pThis = (CPlayBackEntityBase*)param;
	 static FILE* ps = NULL;
	 if (ps == NULL) {
		 ps = fopen("D:/1234.ps", "wb");
	 }
	 if(ps) {
		 fwrite(packet, 1, bytes, ps);
		 fflush(ps);
	 }
	 pThis->OnPsData((unsigned char*)packet, bytes);

	 return 1;
 }

 void CPlayBackEntityBase::pack_video_to_ps_bylibmpeg(int track_id, unsigned char *pData, int nSize, int64_t pts, int64_t dts, bool bKeyFrame)
 {
	 if (m_psmuxer) {
		 ps_muxer_input_write_by_keyframe(m_psmuxer, track_id, bKeyFrame ? 0x0001 : 0, pts * 90LL, dts * 90LL, pData, nSize, bKeyFrame);
	 }
 }

 void CPlayBackEntityBase::pack_audio_to_ps_bylibmpeg(int track_id, unsigned char *pData, int nSize, int64_t pts, int64_t dts, bool bKeyFrame,
	 int profile, int sample_rate, int channels)
 {
	 if (m_psmuxer) {
		 char adts_header_buf[7] = {0};
		 adts_header(adts_header_buf, nSize, profile, sample_rate, channels);

		 unsigned int aac_adts_data_len = nSize + 7;
		 unsigned char* aac_adts_data = new unsigned char[aac_adts_data_len];
		 memset(aac_adts_data, 0, aac_adts_data_len);
		 memcpy(aac_adts_data, adts_header_buf, 7);
		 memcpy(aac_adts_data + 7, pData, nSize);

		 ps_muxer_input_write_by_keyframe(m_psmuxer, track_id, bKeyFrame ? 0x0001 : 0, pts * 90LL, dts * 90LL, aac_adts_data, aac_adts_data_len, bKeyFrame);

		 delete[] aac_adts_data;
	 }
 }

 bool CPlayBackEntityBase::init_libmpeg(AVCodecID video_id, int& video_trackID, AVCodecID audio_id, int& audio_trackID)
 {
	 InfoL << "本地调试将使用libmpeg打包";
	 if (m_psmuxer == NULL) {
		 struct ps_muxer_func_t func;
		 func.alloc = CPlayBackEntityBase::ps_alloc;
		 func.free = CPlayBackEntityBase::ps_free;
		 func.write = CPlayBackEntityBase::ps_write;
		 m_psmuxer = ps_muxer_create(&func, this);
	 }

	 switch (video_id)
	 {
	 case AV_CODEC_ID_H264:
		 video_trackID = video_trackID = ps_muxer_add_stream(m_psmuxer, STREAM_VIDEO_H264, NULL, 0);
		 break;
	 case AV_CODEC_ID_H265:
		 video_trackID = video_trackID = ps_muxer_add_stream(m_psmuxer, STREAM_VIDEO_H265, NULL, 0);
		 break;
	 default:
		 ErrorL << "仅支持264/265";
		 return -1;
		 break;
	 }

	 switch (audio_id)
	 {
	 case AV_CODEC_ID_AAC:
		 audio_trackID = ps_muxer_add_stream(m_psmuxer, STREAM_AUDIO_AAC, NULL, 0);
		 break;
	 default:
		 ErrorL << "仅支持AAC";
		 return -1;
		 break;
	 }
	 
 }