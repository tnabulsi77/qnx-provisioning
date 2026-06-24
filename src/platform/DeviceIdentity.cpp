#include "common/Logger.h"
#include "platform/DeviceIdentity.h"

#include <cstdio>
#include <cstring>
#include <string>

#include <fcntl.h>
#include <unistd.h>

#include <sys/neutrino.h>
#include <sys/mman.h>
#include <hw/inout.h>

#include <iostream>

namespace
{
    constexpr const char* UID_FILE = "/var/device_uid";

    constexpr uintptr_t IMX_OCOTP_CTRL_BASE = 0x47518000;
    constexpr uint32_t UID_OFFSET = 0xC0;
}

std::string DeviceIdentity::GetUid()
{
    std::string uid = ReadUidFromHardware();

    if (uid.empty())
    {
    	std::cerr << "[UID] Failed to read hardware UID" << std::endl;
        return "";
    }

    std::cout << "[UID] SOC_UID=" << uid << std::endl;

    if (!StoreUid(uid))
    {
    	std::cerr << "[UID] Failed to read hardware UID" << std::endl;
    }

    return uid;
}

std::string DeviceIdentity::ReadUidFromHardware()
{
    if (ThreadCtl(_NTO_TCTL_IO, nullptr) == -1)
    {
    	logEvent(
    	    "DeviceIdentity",
    	    "ERROR",
    	    std::string("ThreadCtl failed: ") + strerror(errno));
        return "";
    }

    uintptr_t ocotp =
        mmap_device_io(0x10000, IMX_OCOTP_CTRL_BASE);

    if (ocotp == static_cast<uintptr_t>(-1))
    {
    	logEvent(
    	    "DeviceIdentity",
    	    "ERROR",
    	    std::string("mmap_device_io failed: ") + strerror(errno));
        return "";
    }

    uint32_t uidWords[4];

    uidWords[0] = in32(ocotp + UID_OFFSET + 0x0);
    uidWords[1] = in32(ocotp + UID_OFFSET + 0x4);
    uidWords[2] = in32(ocotp + UID_OFFSET + 0x8);
    uidWords[3] = in32(ocotp + UID_OFFSET + 0xC);

    munmap_device_io(ocotp, 0x10000);

    char uid[33] = {0};

    snprintf(
        uid,
        sizeof(uid),
        "%08x%08x%08x%08x",
        uidWords[3],
        uidWords[2],
        uidWords[1],
        uidWords[0]);

    return std::string(uid);
}

bool DeviceIdentity::StoreUid(const std::string& uid)
{
    int fd = open(
        UID_FILE,
        O_WRONLY | O_CREAT | O_TRUNC,
        0644);

    if (fd == -1)
    {
    	  logEvent(
    	        "DeviceIdentity",
    	        "ERROR",
    	        std::string("open UID_FILE failed: ") + strerror(errno));

        return false;
    }

    bool success = true;

    if (write(fd, uid.c_str(), uid.size()) !=
        static_cast<ssize_t>(uid.size()))
    {

    	logEvent(
    	        "DeviceIdentity",
    	        "ERROR",
    	        std::string("write UID_FILE failed: ") + strerror(errno));
        success = false;
    }

    if (success && write(fd, "\n", 1) != 1)
    {
    	 logEvent(
    	        "DeviceIdentity",
    	        "ERROR",
    	        std::string("write newline failed: ") + strerror(errno));
        success = false;
    }

    close(fd);

    return success;
}
