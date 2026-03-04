#pragma once
#include "MediaZlk.h"
#include "event2/event.h"
#include "event2/thread.h"
struct event_base;

class Application {
public:
	Application();
	virtual ~Application();
public:
	virtual bool Initialize();
	virtual bool Run();
	struct event_base* GetEvBase();
	bool Stop();
protected:
	void LoadLib(const char* dllName);
	bool inited_;
	struct event_base	*evBase_=NULL;
};
