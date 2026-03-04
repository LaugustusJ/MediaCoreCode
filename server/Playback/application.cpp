#include "HttpServer.h"
#include "application.h"


//#include "log.h"

#ifdef _WIN32
#else
#include <dlfcn.h>
#endif

Application::Application():inited_(false) {
	event_init();
#ifdef _WIN32
	evthread_use_windows_threads();
#else
	evthread_use_pthreads();
#endif // _WIN32
}

Application::~Application() {
	
}

bool Application::Initialize() {
	if(evBase_==NULL)
		evBase_ = event_base_new();
	if (!evBase_) {
		//Write_Log(LOGCRIT, "evBase_ == NULL, not enough memory! %s!", __FUNCTION__);
		return false;
	}
	return true;
}

void Application::LoadLib(const char* dllName) {
#if !defined (_WIN32)
	void* handle = NULL;// dlopen(dllName, RTLD_NOW);
	if (!handle)
	{
		//Write_Log(LOGERROR, "dlopen error:%s", dlerror());
}
#else
	LoadLibraryA(dllName);
#endif 
}

bool Application::Run() {
	int n = event_base_dispatch(evBase_);
	return false;
}

bool Application::Stop() {
	return true;
}

struct event_base* Application::GetEvBase() {
	return evBase_;
}
