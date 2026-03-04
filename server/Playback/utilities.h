#pragma once

#include <stdint.h>
#include <set>
#include <map>
#include <string>
#include <vector>
#include <pthread.h>
#include <list>
#if defined (WIN32)
typedef int pid_t;
#define snprintf _snprintf
#else
#include <unistd.h>
#endif

#define FOR_VECTOR(v,i) for(uint32_t i=0;i<(v).size();i++)
#define FOR_VECTOR_ITERATOR(e,v,i) for(vector<e>::iterator i=(v).begin();i!=(v).end();i++)
#define FOR_VECTOR_WITH_START(v,i,s) for(uint32_t i=s;i<(v).size();i++)
#define ADD_VECTOR_END(v,i) (v).push_back((i))
#define ADD_VECTOR_BEGIN(v,i) (v).insert((v).begin(),(i))
#define VECTOR_VAL(i) (*(i))

bool ListFolder(std::string path, std::set<std::string> &result,bool includeFolders, bool recursive);
void Replace(std::string &target, std::string search, std::string replacement);
void Split(const std::string& str, const std::string& separator, std::vector<std::string>& result);
bool FileExists(const std::string& path);
bool CreateFolder(const std::string& path, bool recursive);
bool Movefile(const std::string& src, const std::string& dst);
void CleanOutdatedFiles(const std::string& dir, int days);

#ifndef WIN32
unsigned int GetTickCount();
char* itoa(int value,char *buf,int radix);
#endif

std::string GetCurrentDayStr();
std::string GetCurrentDayStr(uint32_t tm);

std::string GetCurrentTimeStr(int64_t& tm);
void GetCurrentTimeStr(char* szTime);
int64_t GetCurrentTimeMSec();

bool ResolveHostname(const char* hostname, char* ip);
int32_t GetErrorNo();
const char* evutil_format_sockaddr_port(const struct sockaddr *sa, char *out, size_t outlen);

pid_t Fork();
long NumProcessors();
pthread_t CreateWorker(void *(*func)(void *), void *arg);
pthread_t CreateWorker(void *(*func)(void *), void *arg, const char* name);
void SleepMsec(int sec);
int SleepUsTemp(int nMicroseconds);//Î¢Ãë

class Mutex {
public:
	Mutex() {
		pthread_mutexattr_t	mta;
		pthread_mutexattr_init(&mta);
		/* or PTHREAD_MUTEX_RECURSIVE_NP */
		pthread_mutexattr_settype(&mta, PTHREAD_MUTEX_RECURSIVE);
		pthread_mutex_init(&lock_, &mta);
		pthread_mutexattr_destroy(&mta);
	}
	~Mutex() {
#ifdef _WIN32_
		if(lock_)
#endif
		pthread_mutex_destroy(&lock_);
	}

	void lock()	{
#ifdef _WIN32_
		if (lock_)
#endif
		pthread_mutex_lock(&lock_);
	}

	void unlock() {
#ifdef _WIN32_
		if (lock_)
#endif
		pthread_mutex_unlock(&lock_);
	}

	pthread_mutex_t* getNative() {
		return &lock_;
	}

private:
	pthread_mutex_t lock_;
};
//#include "log.h"
class MutexProxy {
public:
	MutexProxy(Mutex& m)
		: m_(m)
	{
		 
		m_.lock();
	 

	}
	~MutexProxy()
	{
	 
		m_.unlock();
		 
	}
private:
	Mutex& m_;
};

class CondVariable {
public:
	CondVariable(Mutex& m) : mutex_(m) {
		pthread_cond_init(&condition_, NULL);
	}

	~CondVariable() {
		pthread_cond_destroy(&condition_);
	}

	void signal() {
		pthread_cond_signal(&condition_);
	}

	void signalAll() {
		pthread_cond_broadcast(&condition_);
	}

	void wait() {
		pthread_cleanup_push(CondVariable::cancellation_cleanup, this);
		pthread_cond_wait(&condition_, mutex_.getNative());
		pthread_cleanup_pop(0);
	}
protected:
	static void cancellation_cleanup(void* arg) {
		CondVariable* c = (CondVariable*)arg;
		c->mutex_.unlock();
	}
private:
	Mutex&           mutex_;
	pthread_cond_t   condition_;
};

template<class T>
class DelayRelease
{
private:
    typedef struct tagDelayNode
    {
        T* obj_;
        int64_t timestamp_;
        tagDelayNode(T* obj)
        {
            obj_ = obj;
            timestamp_ = GetCurrentTimeMSec();
        }
    }DelayNode;
public:
    ~DelayRelease()
    {
        node_lst_lock.lock();
        while (!delay_node_lst_.empty())
        {
            delay_node_lst_.begin()->obj_->Release();
            delay_node_lst_.pop_front();
        }
        node_lst_lock.unlock();
    }
    void Attach(T* obj)
    {
        node_lst_lock.lock();
        delay_node_lst_.push_back(DelayNode(obj));
        node_lst_lock.unlock();
    }

    void ExpireObjRelease(int64_t delay_ms)
    {
        int64_t now = GetCurrentTimeMSec();
        node_lst_lock.lock();
        while (!delay_node_lst_.empty())
        {
            if (now - delay_node_lst_.begin()->timestamp_ < delay_ms)
            {
                break;
            }
            delay_node_lst_.begin()->obj_->Release();
            delay_node_lst_.pop_front();
        }
        node_lst_lock.unlock();
    }
private:
    std::list<DelayNode> delay_node_lst_;
    Mutex node_lst_lock;
};
int GetStrLenUtf8Chinese(const char* str);
