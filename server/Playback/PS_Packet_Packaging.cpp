#include "PS_Packet_Packaging.h"
#include "PS_Define.h"
#include <stdio.h>

static unsigned char PS_header[PS_Packet_Start_Code_Len] = {0x00 , 0x00 , 0x01 , 0xBA};
static unsigned char PS_System_Header[PS_Packet_Start_Code_Len] = {0x00 , 0x00 , 0x01 , 0xBB};
static unsigned char PS_Map_Header[PS_Packet_Start_Code_Len] = {0x00 , 0x00 , 0x01 , 0xBC};
static unsigned char PS_Audio_Pes_Header[PS_Packet_Start_Code_Len] = {0x00 , 0x00 , 0x01 , 0xC0};
static unsigned char PS_Video_Pes_Header[PS_Packet_Start_Code_Len] = {0x00 , 0x00 , 0x01 , 0xE0};

#define PES_PKT_SZ (30 * 1024)
CPSPackaging::CPSPackaging()
{
	m_IFrameCount = 0;
	m_nScrb = 0;
	m_nDts = 0;//m_nDts = 50000;
	m_nVideoPts = 0;//m_nVideoPts = 60000;
	m_nAudioPts = 0;
}

CPSPackaging::~CPSPackaging()
{
	
} 

/*SPS/PPS/I*/
int CPSPackaging::Packet_I_frame(const char* pSrcBuf , int nSrcLen, char* pDestBuf , int& nDestLen ,  unsigned int t)
{
    int nalu_type;
	//if (m_eVType == E_MEDIA_FARME_SUB_TYPE_H264)
	{
		nalu_type = (*(pSrcBuf + 4)) & 0x1f;

		m_nVideoPts = t;

		if (NULL == pSrcBuf || NULL == pDestBuf)
		{
			return PS_Error_Param;
		}

		int nTempLen = 0;
		int nTotalLen = 0;

		//if (7 == nalu_type)
		{
			Packet_PS_header(pDestBuf, nTempLen, true);
			nTotalLen += nTempLen;
			Packet_System_header(pDestBuf + nTotalLen, nTempLen);
			nTotalLen += nTempLen;
			Packet_PS_map(pDestBuf + nTotalLen, nTempLen, 0);
			nTotalLen += nTempLen;
		}
		GeneratePacketsFromFrame(pSrcBuf, nSrcLen, pDestBuf + nTotalLen, nTempLen);
		nTotalLen += nTempLen;

		nDestLen = nTotalLen;

		m_IFrameCount++;
	}
	
	return PS_Error_OK ;
}

int CPSPackaging::Packet_P_frame(const char* pSrcBuf , int nSrcLen, char* pDestBuf , int& nDestLen , unsigned int t)
{
	if ( NULL == pSrcBuf || NULL == pDestBuf )
	{
		return PS_Error_Param;
	}

    m_nVideoPts = t ;
	int nTempLen = 0;
	int nTotalLen = 0;
	Packet_PS_header(pDestBuf , nTempLen , true);
	nTotalLen += nTempLen;
	GeneratePacketsFromFrame(pSrcBuf , nSrcLen , pDestBuf + nTotalLen , nTempLen);
	//Packet_Video_frame(pSrcBuf , nSrcLen , pDestBuf + nTotalLen , nTempLen);
	nTotalLen += nTempLen;
	nDestLen = nTotalLen;
	return PS_Error_OK ;
}

int CPSPackaging::Packet_Audio_frame(const char* pSrcBuf , int nSrcLen, char* pDestBuf , int& nDestLen, unsigned int t)
{
	if ( NULL == pSrcBuf || NULL == pDestBuf )
	{
		return PS_Error_Param;
	}
	
	int nTempLen = 0;
	int nTotalLen = 0;
//	Packet_PS_header(pDestBuf , nTempLen , false);
//	nTotalLen += nTempLen;

     m_nAudioPts = t  ;
    if (0 == m_AudioCount) { 
        Packet_PS_header(pDestBuf ,nTempLen , true);
        nTotalLen += nTempLen;
        Packet_PS_map( pDestBuf + nTotalLen , nTempLen , 1);
        nTotalLen += nTempLen;
    }                
    
    m_AudioCount++;
	Packet_Audio_frame_G711(pSrcBuf, nSrcLen , pDestBuf + nTotalLen , nTempLen);
	nTotalLen += nTempLen;
	nDestLen = nTotalLen;

	return PS_Error_OK ;
}


int i;
int CPSPackaging::Packet_PS_header(char* pDestBuf, int& nLen , bool bVideo, bool bAligned /* = false */)
{
	if ( NULL == pDestBuf)
	{
		return PS_Error_Param;
	}
	
	char temp = 0x00;
	memcpy( pDestBuf, PS_header , PS_Packet_Start_Code_Len);

	//uint64  m_nScrb ;
//	uint64  nScrb ;
	//uint64  video_times ;
	if ( bVideo )
	{
		m_nScrb = m_nVideoPts;
	//	m_nScrb = m_nScrb + OFFSET(m_nFrameRate);
	}
	/*
	if ( bVideo )
	{
		m_nScrb = m_nScrb + OFFSET(m_nFrameRate);
	}
*/
	
	pDestBuf[4]=((0x38&(m_nScrb>>26))|0x44);
	pDestBuf[4]=(pDestBuf[4]|((m_nScrb>>28)&0x03));
				
	pDestBuf[5]=((m_nScrb>>20)&(0xFF));
	temp = ((m_nScrb>>12)&(0xF8));
	pDestBuf[6]=(temp|0x04|((m_nScrb>>13)&0x03));
				
	pDestBuf[7]=((m_nScrb>>5)&(0xFF));
	temp=((((m_nScrb&0x1f)<<3)&0xf8)|0x04);
	
	//system_clock_reference_extension ??Ϊ0  9??bit????λΪ0 
	pDestBuf[8]=(temp|0x03);
	pDestBuf[9]=0x01;
				
	pDestBuf[10]=(MUX_RATE>>14)&0xff;
	pDestBuf[11]=(MUX_RATE>>6)&0xff;
	pDestBuf[12]=(((MUX_RATE<<2)&0xfc)|0x03);

	if ( !bAligned )
	{
		pDestBuf[13] = 0xF8;
		nLen = PS_Header_Len;
	}
	else
	{
		pDestBuf[13] = 0xFA;
		pDestBuf[14] = 0xFF;
		pDestBuf[15] = 0xFF;
		nLen = PS_Header_Len_aligned;
	}
				
	return PS_Error_OK;
}


//?㶫??????system_header????Ҫ??
int CPSPackaging::Packet_System_header(char* pDestBuf, int& nLen)
{
	if ( NULL == pDestBuf)
	{
		return PS_Error_Param;
	}

	memcpy( pDestBuf, PS_System_Header , PS_Packet_Start_Code_Len);

	pDestBuf[4] = 0x00;	
	pDestBuf[5] = 0x0C;

	pDestBuf[6] = 0x80;
	pDestBuf[7] = 0x1E;

	pDestBuf[8] = 0xFF;
	pDestBuf[9] = 0xFE;

	pDestBuf[10] = 0xE1;
	pDestBuf[11] = 0x7F;    

    pDestBuf[12] = 0xE0;
	pDestBuf[13] = 0xE0;

    //pDestBuf[14] = 0xE8;
	pDestBuf[14] = 0xD8;
	pDestBuf[15] = 0xC0;

	pDestBuf[16] = 0xC0;
	pDestBuf[17] = 0x20;  
    
    nLen = 18;  
	return PS_Error_OK;
}

/*
int CPSPackaging::Packet_PS_map(char* pDestBuf, int& nLen,int Compression)
{
	if ( NULL == pDestBuf)
	{
		return PS_Error_Param;
	}

	memcpy( pDestBuf, PS_Map_Header , PS_Packet_Start_Code_Len);

	pDestBuf[4] = 0x00;	
	pDestBuf[5] = 0x18;

	pDestBuf[6] = 0xE1;
	pDestBuf[7] = 0xFF;

	pDestBuf[8] = 0x00;
	pDestBuf[9] = 0x00;

	pDestBuf[10] = 0x00;
	pDestBuf[11] = 0x08;

	//element_info
	pDestBuf[12] = 0x1B;   //H.264

	pDestBuf[13] = 0xE0;
	pDestBuf[14] = 0x00;
	pDestBuf[15] = 0x06;

	//avc timming and hrd descriptor
	pDestBuf[16] = 0x0a;
	pDestBuf[17] = 0x04;
	pDestBuf[18] = 0x65;
	pDestBuf[19] = 0x6e;
	pDestBuf[20] = 0x67;
	pDestBuf[21] = 0x00;

	pDestBuf[22] = 0x90;
	pDestBuf[23] = 0xc0;
	pDestBuf[24] = 0x00;
	pDestBuf[25] = 0x00;

	pDestBuf[26] = 0x23; //2e
	pDestBuf[27] = 0xb9;
	pDestBuf[28] = 0x0f;
	pDestBuf[29] = 0x3d;


	nLen = 30;           //????PS_Map?ĳ??ȶ??ǹ̶???
	//nLen = 30;

	return PS_Error_OK;
}
*/

int CPSPackaging::Packet_PS_map(char* pDestBuf, int& nLen,int Compression)
{
    (void)Compression;
	if ( NULL == pDestBuf)
	{
		return PS_Error_Param;
	}

	memcpy( pDestBuf, PS_Map_Header , PS_Packet_Start_Code_Len);

	pDestBuf[4] = 0x00;	
	pDestBuf[5] = 0x18;

	pDestBuf[6] = 0xE1;
	pDestBuf[7] = 0xFF;

	pDestBuf[8] = 0x00;
	pDestBuf[9] = 0x00;

	pDestBuf[10] = 0x00;
	pDestBuf[11] = 0x0E;

	//element_info
	if(m_eVType==E_MEDIA_FARME_SUB_TYPE_H264)
		pDestBuf[12] = 0x1B;  //H.264
	if (m_eVType == E_MEDIA_FARME_SUB_TYPE_H265)
		pDestBuf[12] = 0x24;  //H.265

	pDestBuf[13] = 0xE0;
	pDestBuf[14] = 0x00;
	pDestBuf[15] = 0x06;

	//avc timming and hrd descriptor
	pDestBuf[16] = 0x0a;
	pDestBuf[17] = 0x04;
	pDestBuf[18] = 0x65;
	pDestBuf[19] = 0x6e;
	pDestBuf[20] = 0x67;
	pDestBuf[21] = 0x00;
 

	if(m_eAType==E_MEDIA_FARME_SUB_TYPE_AAC)
		pDestBuf[22] = 0x0f; // AAC
	else if (m_eAType == E_MEDIA_FARME_SUB_TYPE_PCMA)
		pDestBuf[22] = 0x90; // G.711A
	else if (m_eAType == E_MEDIA_FARME_SUB_TYPE_PCMU)
		pDestBuf[22] = 0x91; // G.711U
	else pDestBuf[22] = 0x00;
	pDestBuf[23] = 0xc0;
	pDestBuf[24] = 0x00;
	pDestBuf[25] = 0x00;

	pDestBuf[26] = 0xea; //CRC32
	pDestBuf[27] = 0x03;
	pDestBuf[28] = 0x70;
	pDestBuf[29] = 0xf3;

	nLen = 30;           //?????PS_Map??3????????1???????
	return PS_Error_OK;
}


//һ??NAL??һ????????????????һ?δ???
int CPSPackaging::Packet_Video_frame(const char* pSrcBuf, int nSrcLen, char* pDestBuf, int& nLen , bool bFirst /*= true*/ , bool bAddNaluStart)
{
	if ( NULL == pSrcBuf || NULL == pDestBuf )
	{
		return PS_Error_Param;
	}

	int nTempLen = 0;
	
	if ( bFirst )
	{
		//m_nDts = m_nVideoPts + OFFSET(m_nFrameRate);
		//m_nVideoPts = m_nVideoPts + OFFSET(m_nFrameRate);
//printf("%s %d %d\n",__FUNCTION__,m_nDts,m_nVideoPts);
	}

	memcpy( pDestBuf , PS_Video_Pes_Header , PS_Packet_Start_Code_Len);

    if (bFirst)
    	nTempLen = 8 + nSrcLen;
    else
        nTempLen = 3 + nSrcLen;
    
    if (bAddNaluStart)
        nTempLen += 4;
    
	//PES???ĳ???
	pDestBuf[4] = (nTempLen >> 8) & 0xFF;
	pDestBuf[5] = nTempLen & 0xFF;
	pDestBuf[6] = 0x8C;
    if (bFirst)
    	pDestBuf[7] = 0x80;
    else
        pDestBuf[7] = 0x00;
	//PTS_DTS_flag = '10';
	if (bFirst)
       	pDestBuf[8] = 0x05;
    else 
        pDestBuf[8] = 0x0;
    
 	if ( bFirst )
 	{
		pDestBuf[9]=((0x0E&(m_nVideoPts>>29))|0x31);
		pDestBuf[10] = ((m_nVideoPts>>22)&(0xFF));
		pDestBuf[11]=(((m_nVideoPts>>14)&(0xFE))|0x01);
		pDestBuf[12]=((m_nVideoPts>>7)&(0xFF));
		pDestBuf[13] = (((m_nVideoPts<<1)&0xFE)|0x01);	
      	nTempLen = 14 ;
 	}
 	else
 	{
		/*pDestBuf[9]  = 0x21;
		pDestBuf[10] = 0x00;
		pDestBuf[11] = 0x01;
		pDestBuf[12] = 0x00;
		pDestBuf[13] = 0x01;*/
      	nTempLen = 9;
 	}
    if (bAddNaluStart){
        static int nalu_start = 0x01000000;
        memcpy(pDestBuf + nTempLen , &nalu_start , sizeof(nalu_start)); 
        nTempLen += 4;
    }
	memcpy(pDestBuf + nTempLen , pSrcBuf , nSrcLen);

	nLen = nTempLen + nSrcLen;
	return PS_Error_OK;
}

int CPSPackaging::Packet_Audio_frame_G711(const char* pSrcBuf , int nSrcLen , char* pDestBuf, int& nLen)
{
	if ( NULL == pSrcBuf || NULL == pDestBuf )
	{
		return PS_Error_Param;
	}
	
	int nTempLen = 0;


	memcpy( pDestBuf , PS_Audio_Pes_Header , PS_Packet_Start_Code_Len);
	
	nTempLen = 8 + nSrcLen;
	//PES???ĳ???
	pDestBuf[4] = (nTempLen >> 8) & 0xFF;
	pDestBuf[5] = nTempLen & 0xFF;
	
	pDestBuf[6] = 0x88;
	pDestBuf[7] = 0x80;
	
	//PTS_DTS_flag = '10';
	pDestBuf[8] = 0x05;
	
	pDestBuf[9]=((0x0E&(m_nAudioPts>>29))|0x31);
	pDestBuf[10] = ((m_nAudioPts>>22)&(0xFF));
	pDestBuf[11]=(((m_nAudioPts>>14)&(0xFE))|0x01);
	pDestBuf[12]=((m_nAudioPts>>7)&(0xFF));
	pDestBuf[13] = (((m_nAudioPts<<1)&0xFE)|0x01);	
	
	nTempLen = 14 ;
	
	memcpy(pDestBuf + nTempLen , pSrcBuf , nSrcLen);
	nLen = nTempLen + nSrcLen;
	
	return PS_Error_OK;
}


int CPSPackaging::GeneratePacketsFromFrame(const char* pSrcBuf , int nSrcLen , char* pDestBuf , int& nLen)
{	
	int nLeaveSize = nSrcLen;
	int nPacketCount = 0;
	int nOldIndex = 0;
	int nPacketNalLen = 0;
	int	nTotalLen = 0;
	
	for (int i = 0; nLeaveSize > 0;)
	{
		bool bFirst = nPacketCount == 0 ;
		int nCopyLen = nLeaveSize >= PES_PKT_SZ ? PES_PKT_SZ : nLeaveSize;
		int nPacketNalLen = 0;
		Packet_Video_frame(pSrcBuf + nOldIndex, nCopyLen, pDestBuf + nTotalLen, nPacketNalLen, bFirst, false);
		nOldIndex += nCopyLen;
		nTotalLen += nPacketNalLen;
		nPacketCount++;
		nLeaveSize -= nCopyLen;
	}
	nLen = nTotalLen;
 
	return PS_Error_OK;

}	
