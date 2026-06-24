// <iostream> retained for std::cerr in the catch block (last-resort safety net)
#include <iostream>
#include <filesystem>
#include <memory>

// Transport
#include "transport/CurlHttpClient.h"
#include "transport/TlsContext.h"

// Crypto
#include "crypto/PKCS7Decoder.h"
#include "crypto/CSRBuilder.h"

// EST
#include "est/CACertsService.h"
#include "est/EnrollmentService.h"
#include "est/ReEnrollService.h"

// Trust
#include "trust/TrustStoreManager.h"

// Platform
#include "platform/DeviceIdentity.h"
#include "platform/DeviceState.h"

// Common
#include "common/Logger.h"

constexpr const char* DEVICE_CERT =
    "/etc/ssl/device/device.crt";

constexpr const char* DEVICE_KEY =
    "/etc/ssl/device/device.key";

constexpr const char* CA_PATH =
    "/usr/ssl/certs";

constexpr const char* ARG_TEST_MODE = "--mode=test";

int main(int argc, char* argv[])
{
    try
    {
        logEvent(LogLevel::INFO, "Wiring test...");

        //--------------------------------------------------
        // Parse arguments
        //--------------------------------------------------

        bool testMode = false;

        for (int i = 1; i < argc; ++i)
        {
            std::string arg(argv[i]);

            if (arg == ARG_TEST_MODE)
            {
                testMode = true;
            }
        }

        logEvent(
            LogLevel::INFO,
            std::string("[Mode] testMode=") +
            (testMode ? "1" : "0"));

        //--------------------------------------------------
        // Construct services
        //--------------------------------------------------

        // TLS context is initially no-client-cert; updated after state
        // detection to use existing credentials only when they are valid.
        CurlHttpClient httpClient(
            std::make_shared<TlsContext>("", "", CA_PATH));

        PKCS7Decoder pkcs7Decoder;
        CSRBuilder csrBuilder;

        TrustStoreManager trustStore(CA_PATH);

        CACertsService caCertsService(
            httpClient,
            pkcs7Decoder,
            trustStore);

        EnrollmentService enrollmentService(
            httpClient,
            pkcs7Decoder);

        ReEnrollService reenrollService(
            httpClient,
            pkcs7Decoder);

        //--------------------------------------------------
        // Determine device state
        //--------------------------------------------------

        DeviceStateManager stateManager;

        DeviceState state =
            stateManager.detect(
                DEVICE_KEY,
                DEVICE_CERT);

        RequiredAction action =
            stateManager.determineAction(
                state);

        logEvent(
            LogLevel::INFO,
            std::string("[STATE] ") +
            DeviceStateManager::toString(state));

        // Only enable mTLS when credentials are confirmed valid and matching.
        // FullEnroll paths (/cacerts, /simpleenroll) are server-auth only.
        if (state == DeviceState::Valid)
        {
            httpClient.setTlsContext(
                std::make_shared<TlsContext>(
                    DEVICE_CERT,
                    DEVICE_KEY,
                    CA_PATH));
        }

        //--------------------------------------------------
        // Unrecoverable states
        //--------------------------------------------------

        if (action == RequiredAction::Abort)
        {
            logEvent(
                LogLevel::ERROR,
                std::string("Fatal device state: ") +
                DeviceStateManager::toString(state));

            return 1;
        }

        //--------------------------------------------------
        // Obtain UID (skipped for Abort — checked above)
        //--------------------------------------------------

        std::string uid =
            DeviceIdentity::GetUid();

        if (uid.empty())
        {
            logEvent(
                LogLevel::ERROR,
                "Failed to obtain device UID");

            return 1;
        }

        logEvent(
            LogLevel::INFO,
            "Device UID: " + uid);

        //--------------------------------------------------
        // Full Enroll
        //--------------------------------------------------

        if (action == RequiredAction::FullEnroll)
        {
            logEvent(LogLevel::INFO, "[Recovery] FULL ENROLL");

            if (!std::filesystem::remove(DEVICE_CERT) &&
                std::filesystem::exists(DEVICE_CERT))
            {
                logEvent(LogLevel::WARN, "Failed to remove device cert");
            }

            if (!std::filesystem::remove(DEVICE_KEY) &&
                std::filesystem::exists(DEVICE_KEY))
            {
                logEvent(LogLevel::WARN, "Failed to remove device key");
            }

            caCertsService.execute();

            ByteBuffer csr =
                csrBuilder.generateCSR(
                    DEVICE_KEY,
					uid);

            enrollmentService.enroll(csr);

            return 0;
        }

        //--------------------------------------------------
        // ReEnroll
        //--------------------------------------------------

        if (testMode)
        {
            logEvent(LogLevel::INFO, "[ReEnroll] Test mode trigger");
        }

        bool forceReenroll =
            (action == RequiredAction::ReEnroll) || testMode;

        if (reenrollService.needsReenroll(
                DEVICE_CERT,
                5) ||
            forceReenroll)
        {
            caCertsService.execute();

            // Do NOT remove DEVICE_CERT here — it is required for mTLS
            // authentication on the POST /reenroll request.
            // ReEnrollService::writeCertificateAtomic replaces it on success.

            // Reuse the existing key so the cert/key pair stays valid
            // for the mTLS handshake on POST /reenroll.
            ByteBuffer csr =
                csrBuilder.generateCSRFromExistingKey(
                    DEVICE_KEY,
                    uid);

            if (!reenrollService.reenroll(csr))
            {
                logEvent(
                    LogLevel::ERROR,
                    "[ERROR] ReEnroll failed -> fallback FULL ENROLL");

                // Remove stale cert + key before full re-enrollment
                if (!std::filesystem::remove(DEVICE_CERT) &&
                    std::filesystem::exists(DEVICE_CERT))
                {
                    logEvent(LogLevel::WARN, "Failed to remove device cert during fallback");
                }

                if (!std::filesystem::remove(DEVICE_KEY) &&
                    std::filesystem::exists(DEVICE_KEY))
                {
                    logEvent(LogLevel::WARN, "Failed to remove device key during fallback");
                }

                // Clear mTLS client cert — /simpleenroll is server-auth only
                httpClient.setTlsContext(
                    std::make_shared<TlsContext>("", "", CA_PATH));

                logEvent(LogLevel::INFO, "[Recovery] FULL ENROLL");

                csr =
                    csrBuilder.generateCSR(
                        DEVICE_KEY,
						uid);

                enrollmentService.enroll(csr);

                return 0;
            }

            logEvent(LogLevel::INFO, "Re-enroll successful");

            return 0;
        }

        //--------------------------------------------------
        // Valid State
        //--------------------------------------------------

        logEvent(LogLevel::INFO, "[System] Device state VALID");

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr
            << "[FATAL] "
            << e.what()
            << std::endl;

        logEvent(
            LogLevel::ERROR,
            std::string("Fatal exception: ") +
            e.what());

        return 1;
    }
}
