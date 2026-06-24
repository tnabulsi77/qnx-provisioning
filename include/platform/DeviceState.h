#pragma once

#include <string>

enum class DeviceState
{
    Valid,

    MissingKey,
    MissingCert,
    MissingKeyAndCert,

    CorruptCert,
    CorruptKey,
    CertKeyMismatch,

    MissingBootstrapCA,
    InvalidSystemTime
};

enum class RequiredAction
{
    None,
    FullEnroll,
    ReEnroll,
    Abort
};

class DeviceStateManager
{
public:
    DeviceState detect(
        const std::string& keyPath,
        const std::string& certPath);

    RequiredAction determineAction(
        DeviceState state) const;

    static const char* toString(
        DeviceState state);
};
