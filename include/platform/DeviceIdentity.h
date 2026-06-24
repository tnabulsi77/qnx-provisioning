#pragma once

#include <string>

class DeviceIdentity
{
public:
    static std::string GetUid();

private:
    static std::string ReadUidFromHardware();
    static bool StoreUid(const std::string& uid);
    static std::string GetDeviceSerial();
};
