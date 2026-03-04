#include "utilities.h"

#include <event2/http.h>
#include <event2/buffer.h>
#include <event2/bufferevent.h>

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

#if defined(WIN32)
#include <windows.h>
#include <ws2ipdef.h>
#include <Shlwapi.h>
#include <Strsafe.h>
#include <sys/stat.h>
#define snprintf _snprintf
#else
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <linux/sockios.h>
#include <sys/ioctl.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <dirent.h>
#include <errno.h>
#endif

#include <string.h>
#include <time.h>
 

pthread_t CreateWorker(void *(*func)(void *), void *arg) {
	pthread_t       thr;
	pthread_attr_t  attr;
	int             ret;

	pthread_attr_init(&attr);

	if ((ret = pthread_create(&thr, &attr, func, arg)) != 0) {
		//Write_Log(LOGERROR, "Can't create thread: %s\n", strerror(ret));
	}

	return thr;
}

pthread_t CreateWorker(void *(*func)(void *), void *arg, const char* name) {
	pthread_t       thr;
	pthread_attr_t  attr;
	int             ret;

	pthread_attr_init(&attr);

	if ((ret = pthread_create(&thr, &attr, func, arg)) != 0) {
		//Write_Log(LOGERROR, "Can't create thread: %s", strerror(ret));
	}

#ifndef WIN32
	if (!name) {
		char buf[16];
		static int index = 0;
		snprintf(buf,16,"thread:%d", index++);
		pthread_setname_np(thr, buf);
	} else {
		pthread_setname_np(thr, name);
	}

#endif
	return thr;
}

void SleepMsec(int sec) {
#ifdef WIN32
	Sleep(sec);
#else
	usleep(sec *1000);
#endif
}

void Replace(std::string &target, std::string search, std::string replacement) {
	if (search == replacement)
		return;
	if (search == "")
		return;
	std::string::size_type i = std::string::npos;
	std::string::size_type lastPos = 0;
	while ((i = target.find(search, lastPos)) != std::string::npos) {
		target.replace(i, search.length(), replacement);
		lastPos = i + replacement.length();
	}
}

void Split(const std::string& str, const std::string& separator, std::vector<std::string>& result) {
	result.clear();
	std::string::size_type position = str.find(separator);
	std::string::size_type lastPosition = 0;
	uint32_t separatorLength = separator.length();

	while (position != str.npos) {
		ADD_VECTOR_END(result, str.substr(lastPosition, position - lastPosition));
		lastPosition = position + separatorLength;
		position = str.find(separator, lastPosition);
	}
	ADD_VECTOR_END(result, str.substr(lastPosition, std::string::npos));
}

bool FileExists(const std::string& path) {
#if defined(WIN32)
	char *lpStr2 = (char *) path.c_str();
	if (PathFileExistsA(lpStr2))
		return true;
	else
		return false;
#else
	struct stat fileInfo;
	if (stat(path.c_str(), &fileInfo) == 0) {
		return true;
	} else {
		return false;
	}
#endif
}

bool CreateFolder(const std::string& path, bool recursive) {
#if defined(WIN32)
	std::vector<std::string> result;
	Split(path, "/", result);

	for (const std::string& dir : result) {
		CreateDirectoryA(dir.c_str(), nullptr);
	}
	return true;
#else
	char command[512];
	snprintf(command, 512, "mkdir %s %s", recursive ? "-p" : "", path.c_str());
	if (system(command) != 0) {
		//Write_Log(LOGERROR, "Unable to create folder %s", path.c_str());
		return false;
	}
	return true;
#endif
}

bool Movefile(const std::string& src, const std::string& dst) {
#if defined(WIN32)
	if (rename(src.c_str(), dst.c_str()) != 0) {
		//Write_Log(LOGERROR, "Unable to move file from %s to %s", src.c_str(), dst.c_str());
		return false;
	}
	return true;
#else
	char command[512];
	snprintf(command, 512, "mv %s %s", src.c_str(), dst.c_str());
	if (system(command) != 0) {
		//Write_Log(LOGERROR, "Unable to move file from %s to %s", src.c_str(), dst.c_str());
		return false;
	}
	return true;
#endif
}

bool ResolveHostname(const char* hostname,char* ip) {
	if (!hostname)
		return false;
	if (!ip)
		return false;

	struct hostent *hostent = gethostbyname(hostname);
	if (hostent == NULL)
		return false;
	if (hostent->h_length <= 0)
		return false;
	sprintf(ip, "%hhu.%hhu.%hhu.%hhu",
		(ev_uint8_t) hostent->h_addr_list[0][0],
		(ev_uint8_t) hostent->h_addr_list[0][1],
		(ev_uint8_t) hostent->h_addr_list[0][2],
		(ev_uint8_t) hostent->h_addr_list[0][3]);

	return true;
}

void GetCurrentTimeStr(char* szTime) {
	struct tm tm1;
	struct timeval tv;
	evutil_gettimeofday(&tv, NULL);

	time_t t = tv.tv_sec;

#ifdef WIN32
	tm1 = *localtime(&t);
#else
	localtime_r(&tv.tv_sec, &tm1 );
#endif

	if (szTime)
		sprintf(szTime, "%4.4d-%2.2d-%2.2d %2.2d:%2.2d:%2.2d.%*d",
		tm1.tm_year+1900, tm1.tm_mon+1, tm1.tm_mday,
		tm1.tm_hour, tm1.tm_min, tm1.tm_sec, 6, tv.tv_usec);

}

std::string GetCurrentDayStr(uint32_t tm) {
	char buf[32] = "";
	struct tm tm1;
	time_t t = tm;
#ifdef WIN32
	tm1 = *localtime(&t);
#else
	localtime_r(&t, &tm1);
#endif
	sprintf(buf, "%4.4d%2.2d%2.2d", tm1.tm_year + 1900, tm1.tm_mon + 1, tm1.tm_mday);
	return buf;
}

std::string GetCurrentTimeStr(int64_t& tm) {
	char buf[32] = "";
	struct timeval tv;
	evutil_gettimeofday(&tv, NULL);	
	tm = int64_t(tv.tv_sec)*1000 + tv.tv_usec /1000;
	snprintf(buf, 32, "%lld", tm);
	return buf;
}

int64_t GetCurrentTimeMSec() {
	struct timeval tv;
	evutil_gettimeofday(&tv, NULL);	
	int64_t timeNow = int64_t(tv.tv_sec)*1000 + tv.tv_usec /1000;
	return timeNow;
}

std::string GetCurrentDayStr() {
	char buf[32] = "";
	struct tm tm1;
	struct timeval tv;
	evutil_gettimeofday(&tv, NULL);
	time_t t = tv.tv_sec;
#ifdef WIN32
	tm1 = *localtime(&t);
#else
	localtime_r(&tv.tv_sec, &tm1 );
#endif
	if (buf)
		sprintf(buf, "%4.4d%2.2d%2.2d",
		tm1.tm_year + 1900, tm1.tm_mon + 1, tm1.tm_mday);

	return buf;
}

#ifndef WIN32
unsigned int GetTickCount()
{
	struct timeval	TV;

	gettimeofday(&TV, NULL);

	return TV.tv_sec * 1000 + TV.tv_usec / 1000;
}

char* itoa(int value,char *buf,int radix) { 
	snprintf(buf,radix, "%d", value);
	return buf;
}
#endif

int32_t GetErrorNo() {
	int error = 0;
#if defined(WIN32)
	error = WSAGetLastError();
#else
	error = errno;
#endif
	return error;
}

const char *
	evutil_format_sockaddr_port(const struct sockaddr *sa, char *out, size_t outlen)
{
	char b[128];
	const char *res=NULL;
	int port;
	if (sa->sa_family == AF_INET) {
		const struct sockaddr_in *sin = (const struct sockaddr_in*)sa;
		res = evutil_inet_ntop(AF_INET, &sin->sin_addr,b,sizeof(b));
		port = ntohs(sin->sin_port);
		if (res) {
			evutil_snprintf(out, outlen, "%s:%d", b, port);
			return out;
		}
	} else if (sa->sa_family == AF_INET6) {
		const struct sockaddr_in6 *sin6 = (const struct sockaddr_in6*)sa;
		res = evutil_inet_ntop(AF_INET6, &sin6->sin6_addr,b,sizeof(b));
		port = ntohs(sin6->sin6_port);
		if (res) {
			evutil_snprintf(out, outlen, "[%s]:%d", b, port);
			return out;
		}
	}

	evutil_snprintf(out, outlen, "<addr with socktype %d>",
		(int)sa->sa_family);
	return out;
}

pid_t Fork() {
#if defined (WIN32)
	return -1;
#else
	return fork();
#endif
}

long NumProcessors() {
#if defined (WIN32)
	SYSTEM_INFO sys_info;
	::GetSystemInfo (&sys_info);
	return sys_info.dwNumberOfProcessors;
#else 
	return ::sysconf (_SC_NPROCESSORS_CONF);
#endif
}

#ifdef WIN32
bool ListFolder(std::string path, std::set<std::string> &result,
	bool includeFolders, bool recursive) {
		WIN32_FIND_DATAA ffd;
		char szDir[MAX_PATH];
		HANDLE hFind = INVALID_HANDLE_VALUE;
		DWORD dwError = 0;

		// Check that the input path plus 3 is not longer than MAX_PATH.
		// Three characters are for the "\*" plus NULL appended below.
		if (path.size() > (MAX_PATH - 3)) {
			//Write_Log(LOGWARNING, "Directory path is too long: %s.", path.c_str());
			return false;
		}

		// Prepare string for use with FindFile functions.  First, copy the
		// string to a buffer, then append '\*' to the directory name.

		StringCchCopyA(szDir, MAX_PATH, path.c_str());
		StringCchCatA(szDir, MAX_PATH, "\\*");


		// Find the first file in the directory.

		hFind = FindFirstFileA(szDir, &ffd);
		if (hFind == INVALID_HANDLE_VALUE) {
			//Write_Log(LOGERROR, "Unable to open folder %s", path.c_str());
			return false;
		}

		do {
			std::string entry = ffd.cFileName;
			if ((entry == ".") || (entry == "..")) {
				continue;
			}

			entry = path + entry;

			if (entry == "")
				continue;

			if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				if (includeFolders) {
					//ADD_VECTOR_END(result, entry);
					result.insert(entry);
				}
				if (recursive) {
					if (!ListFolder(entry, result, includeFolders, recursive)) {
						//Write_Log(LOGERROR, "Unable to list folder");
						FindClose(hFind);
						return false;
					}
				}
			} else {
				//ADD_VECTOR_END(result, entry);
				result.insert(entry);
			}
		} while (FindNextFileA(hFind, &ffd) != 0);

		dwError = GetLastError();
		if (dwError != ERROR_NO_MORE_FILES) {
			//Write_Log(LOGWARNING, "Unable to find first file");
			FindClose(hFind);
			return false;
		}
		FindClose(hFind);
		return true;
}
#else
bool ListFolder(std::string path, std::set<std::string> &result,
	bool includeFolders, bool recursive) {
		if (path == "")
			path = ".";
		if (path[path.size() - 1] != '/')
			path += "/";

		DIR *pDir = NULL;
		pDir = opendir(path.c_str());
		if (pDir == NULL) {
			int err = errno;
			//Write_Log(LOGERROR, "Unable to open folder: %s (%d) %s", path.c_str(), err, strerror(err));
			return false;
		}

		struct dirent *pDirent = NULL;
		while ((pDirent = readdir(pDir)) != NULL) {
			std::string entry = pDirent->d_name;
			if ((entry == ".") || (entry == "..")) {
					continue;
			}

			entry = path + entry;

			if (entry == "")
				continue;

			if (pDirent->d_type == DT_UNKNOWN) {
				struct stat temp;
				if (stat(path.c_str(), &temp) != 0) {
					//Write_Log(LOGWARNING, "Unable to stat entry %s", entry.c_str());
					continue;
				}
				pDirent->d_type = ((temp.st_mode & S_IFDIR) == S_IFDIR) ? DT_DIR : DT_REG;
			}

			switch (pDirent->d_type) {
			case DT_DIR:
				{
					if (includeFolders) {
						//ADD_VECTOR_END(result, entry);
						result.insert(entry);
					}
					if (recursive) {
						if (!ListFolder(entry, result, includeFolders, recursive)) {
							//Write_Log(LOGERROR, "Unable to list folder");
							closedir(pDir);
							return false;
						}
					}
					break;
				}
			case DT_REG:
				{
					//ADD_VECTOR_END(result, entry);
					result.insert(entry);
					break;
				}
			default:
				{
					//Write_Log(LOGWARNING, "Invalid dir entry detected");
					break;
				}
			}
		}

		closedir(pDir);
		return true;
}
#endif

void CleanOutdatedFiles(const std::string& dir, int days) {
	std::set<std::string> result;
	bool successd = ListFolder(dir, result, false, false);
	if (!successd) {
		//Write_Log(LOGWARNING, "Unable to list folder, %s", dir.c_str());
		return;
	}
	for (auto it = result.begin(); it != result.end(); it++) {
		const std::string& path = *it;
		struct stat fileSt;
		stat(path.c_str(), &fileSt);
		if (fileSt.st_mtime + days * 86400 < time(NULL)) {
			if (remove(path.c_str()) != 0) {
				//Write_Log(LOGWARNING, "Unable to delete file, %s", path.c_str());
			}
		}
	}
}
   int SleepUsTemp(int nMicroseconds)//微秒
{
	if (nMicroseconds <= 0)
		return 0;
#ifdef WIN32
	SleepEx(nMicroseconds, false);
#else	
	struct timeval tv;
	tv.tv_sec = nMicroseconds / 1000000;
	tv.tv_usec = nMicroseconds * 1000 % 1000000;

	while (1)
	{
		select(0, NULL, NULL, NULL, &tv);

		if (0 == tv.tv_sec && 0 == tv.tv_usec)
			break;
	}
#endif
	return 0;
}
   int GetStrLenUtf8Chinese(const char* str)
   {
	   if (!str) return 0;

	   int len = (int)strlen(str);

	   int ret = 0;

	   for (const char* sptr = str; (sptr - str) < len && *sptr;)
	   {
		   unsigned char ch = (unsigned char)(*sptr);

		   if (ch < 0x80)
		   {
			   sptr++;	// ascii
			   ret++;
		   }
		   else if (ch < 0xc0)
		   {
			   sptr++;	// invalid char
		   }
		   else if (ch < 0xe0)
		   {
			   sptr += 2;
			   ret++;
		   }
		   else if (ch < 0xf0)
		   {
			   sptr += 3;
			   ret++;
		   }
		   else
		   {
			   // 统一4个字节
			   sptr += 4;
			   ret++;
		   }
	   }

	   return ret;
   }