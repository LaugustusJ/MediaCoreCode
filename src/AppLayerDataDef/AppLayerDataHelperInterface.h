#ifndef APPLAYER_DATA_HELPER_H
#define APPLAYER_DATA_HELPER_H
#include<iostream>
#include<string>
#include<map>
#include<memory>
using namespace std;
#include"AppLayerDataPIDDef.h"
class IAppLayerDataHelper
{
public:
    virtual bool  AutoInitializeApplyayerData() {
        return false;
    };

    virtual void SetAppLayerData(int nKey, void* pAppLayerData) {};
    virtual void GetApplayerData(int nKey, void* pAppLayerData) {};
    virtual long long  GetPropertyValueAsInt(int nPID) {
        return 0;
    };
    virtual std::string  GetPropertyValueAsString(int nPID) {
        return "";
    };
public:
    virtual bool SetProperty(int nPID, void* pData, int nSize) {
        return false;
    };
    virtual bool GetProperty(int nPID, void* pData, int nSize) {
        return false;
    };
    virtual bool GetPropertySize(int nPID, int* nSize) {
        return 0;
    };
};
std::shared_ptr<IAppLayerDataHelper> CreateAppLayerDataHelper();
#endif