#pragma once 
 #include "AppLayerDataHelperInterface.h"
#include "AppLayerDataPIDDef.h"
#include <mutex>
struct _tagAppLayerData
{
    std::map<int/*PID*/, void*>m_AppLayDataMap;
};

class CAppLayerDataHelper :public  IAppLayerDataHelper
{
public:
    CAppLayerDataHelper();
    ~CAppLayerDataHelper();
public:
    bool  AutoInitializeApplyayerData();
    void  GetApplayerData(int nKey, void* pAppLayerData);

    virtual void SetAppLayerData(int nKey, void *pAppLayerData);
    virtual long long  GetPropertyValueAsInt(int nPID);
    virtual std::string  GetPropertyValueAsString(int nPID);
public:
    virtual bool SetProperty(int nPID, void* pData, int nSize);
    virtual bool GetProperty(int nPID, void* pData, int nSize);
    virtual bool GetPropertySize(int nPID, int* nSize);
protected:
    _tagAppLayerData m_ExtraData;
    std::string m_strStreamRtpSSRC;
    std::recursive_mutex m_DataMutex;
};