/*
 * Copyright (c) 2016 The CMICT_MediaKit project authors. All Rights Reserved.
 *
 * This file is part of CMICT_MediaKit(https://github.com/xia-chu/CMICT_MediaKit).
 *
 * Use of this source code is governed by MIT license that can be found in the
 * LICENSE file in the root of the source tree. All contributing project authors
 * may be found in the AUTHORS file in the root of the source tree.
 */

#ifndef  CMICT_MEDIAKIT_1078PROTOCOLDEF_H
#define  CMICT_MEDIAKIT_1078PROTOCOLDEF_H
#if defined(ENABLE_1078)
 

namespace mediakit{

	enum E_JTT_1078_VERSION
	{
		E_JTT_1078_VERSION_UNKOWN = -1,
		E_JTT_1078_VERSION_2013 = 0,
		E_JTT_1078_VERSION_2016 = 1,
		E_JTT_1078_VERSION_2019 = 2,

	};
	enum E_JTT_1078_VERSION_FRAME_TYPE
	{
		E_JTT_1078_VERSION_FRAME_TYPE_UNKOWN = -1,
		E_JTT_1078_VERSION_FRAME_TYPE_V_I_FRAME = 0,
		E_JTT_1078_VERSION_FRAME_TYPE_V_P_FRAME = 1,
		E_JTT_1078_VERSION_FRAME_TYPE_V_B_FRAME = 2,
		E_JTT_1078_VERSION_FRAME_TYPE_A_FRAME = 3,
		E_JTT_1078_VERSION_FRAME_TYPE_ORTHER_FRAME = 4
	};
#pragma pack(push)
#pragma pack (1)
	typedef struct Jt1078VideoRtpPacket_T {

		unsigned char head[4];
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char v : 2;
		unsigned char p : 1;
		unsigned char x : 1;
		unsigned char cc : 4;
		unsigned char m : 1;
		unsigned char pt : 7;
#else
		unsigned char cc : 4;
		unsigned char x : 1;
		unsigned char p : 1;
		unsigned char v : 2;
		unsigned char pt : 7;
		unsigned char m : 1;
#endif
		unsigned short seq;
		unsigned char sim[6];
		unsigned char ch;
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char frame_type : 4;
		unsigned char packet_type : 4;
#else
		unsigned char packet_type : 4;
		unsigned char frame_type : 4;
#endif
		int64_t timestamp;
		unsigned short i_frame_interval;
		unsigned short frame_interval;
		unsigned short payload_size;

	}Jt1078VideoRtpPacket;

	typedef struct Jt1078VideoRtpPacket2019_T {

		unsigned char head[4];
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char v : 2;
		unsigned char p : 1;
		unsigned char x : 1;
		unsigned char cc : 4;
		unsigned char m : 1;
		unsigned char pt : 7;
#else
		unsigned char cc : 4;
		unsigned char x : 1;
		unsigned char p : 1;
		unsigned char v : 2;
		unsigned char pt : 7;
		unsigned char m : 1;
#endif
		unsigned short seq;
		unsigned char sim[10];
		unsigned char ch;
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char frame_type : 4;
		unsigned char packet_type : 4;
#else
		unsigned char packet_type : 4;
		unsigned char frame_type : 4;
#endif
		int64_t timestamp;
		unsigned short i_frame_interval;
		unsigned short frame_interval;
		unsigned short payload_size;

	}Jt1078VideoRtpPacket2019;

	typedef struct Jt1078AudioRtpPacket_T {

		unsigned char head[4];
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char v : 2;
		unsigned char p : 1;
		unsigned char x : 1;
		unsigned char cc : 4;
		unsigned char m : 1;
		unsigned char pt : 7;
#else
		unsigned char cc : 4;
		unsigned char x : 1;
		unsigned char p : 1;
		unsigned char v : 2;
		unsigned char pt : 7;
		unsigned char m : 1;
#endif
		unsigned short seq;
		unsigned char sim[6];
		unsigned char ch;
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char frame_type : 4;
		unsigned char packet_type : 4;
#else
		unsigned char packet_type : 4;
		unsigned char frame_type : 4;
#endif
		int64_t timestamp;
		unsigned short payload_size;

	}Jt1078AudioRtpPacket;

	typedef struct Jt1078AudioRtpPacket2019_T {

		unsigned char head[4];
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char v : 2;
		unsigned char p : 1;
		unsigned char x : 1;
		unsigned char cc : 4;
		unsigned char m : 1;
		unsigned char pt : 7;
#else
		unsigned char cc : 4;
		unsigned char x : 1;
		unsigned char p : 1;
		unsigned char v : 2;
		unsigned char pt : 7;
		unsigned char m : 1;
#endif
		unsigned short seq;
		unsigned char sim[10];
		unsigned char ch;
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char frame_type : 4;
		unsigned char packet_type : 4;
#else
		unsigned char packet_type : 4;
		unsigned char frame_type : 4;
#endif
		int64_t timestamp;
		unsigned short payload_size;

	}Jt1078AudioRtpPacket2019;

	typedef struct Jt1078OtherRtpPacket_T {

		unsigned char head[4];
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char v : 2;
		unsigned char p : 1;
		unsigned char x : 1;
		unsigned char cc : 4;
		unsigned char m : 1;
		unsigned char pt : 7;
#else
		unsigned char cc : 4;
		unsigned char x : 1;
		unsigned char p : 1;
		unsigned char v : 2;
		unsigned char pt : 7;
		unsigned char m : 1;
#endif
		unsigned short seq;
		unsigned char sim[6];
		unsigned char ch;
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char frame_type : 4;
		unsigned char packet_type : 4;
#else
		unsigned char packet_type : 4;
		unsigned char frame_type : 4;
#endif
		unsigned short payload_size;

	}Jt1078OtherRtpPacket;

	typedef struct Jt1078OtherRtpPacket2019_T {

		unsigned char head[4];
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char v : 2;
		unsigned char p : 1;
		unsigned char x : 1;
		unsigned char cc : 4;
		unsigned char m : 1;
		unsigned char pt : 7;
#else
		unsigned char cc : 4;
		unsigned char x : 1;
		unsigned char p : 1;
		unsigned char v : 2;
		unsigned char pt : 7;
		unsigned char m : 1;
#endif
		unsigned short seq;
		unsigned char sim[10];
		unsigned char ch;
#ifdef IS_JT1078RTP_BIGENDIAN
		unsigned char frame_type : 4;
		unsigned char packet_type : 4;
#else
		unsigned char packet_type : 4;
		unsigned char frame_type : 4;
#endif
		unsigned short payload_size;

	}Jt1078OtherRtpPacket2019;

#pragma  pack(pop)

}//namespace mediakit
#endif
#endif//defined(ENABLE_RTPPROXY)

