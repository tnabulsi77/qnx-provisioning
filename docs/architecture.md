# mfg_qnx+ Architecture

## System Overview

```mermaid
graph TD
    subgraph MAIN["main.cpp — Orchestrator"]
        A([Start]) --> B[Parse Args\n--mode=test]
        B --> C[Construct Services]
        C --> D[DeviceStateManager::detect]
        D --> E{RequiredAction}
        E -->|Abort| F([Exit 1\nFatal State])
        E -->|FullEnroll| G[Full Enroll Flow]
        E -->|ReEnroll / testMode / Expiry| H[ReEnroll Flow]
        E -->|None| I([Exit 0\nState VALID])
    end

    subgraph FULL_ENROLL["Full Enroll Flow"]
        G --> G1[Remove stale cert + key]
        G1 --> G2[CACertsService::execute\nGET /cacerts]
        G2 --> G3[CSRBuilder::generateCSR\nnew RSA-2048 key + CSR]
        G3 --> G4[EnrollmentService::enroll\nPOST /simpleenroll]
        G4 --> G5([Exit 0])
    end

    subgraph REENROLL["ReEnroll Flow"]
        H --> H1[CACertsService::execute\nGET /cacerts]
        H1 --> H2[CSRBuilder::generateCSRFromExistingKey\nreuse existing key]
        H2 --> H3[ReEnrollService::reenroll\nPOST /reenroll mTLS]
        H3 -->|Success| H4[writeCertAtomic\nrename tmp → device.crt]
        H4 --> H5([Exit 0\nRe-enroll successful])
        H3 -->|Fail| H6[Clear mTLS context\nRemove cert + key]
        H6 --> H7[CSRBuilder::generateCSR\nnew key pair]
        H7 --> H8[EnrollmentService::enroll\nPOST /simpleenroll]
        H8 --> H9([Exit 0\nFallback FULL ENROLL])
    end
```

## Component Dependency Map

```mermaid
graph LR
    subgraph Platform
        DS[DeviceStateManager\ndetect / determineAction]
        DI[DeviceIdentity\nGetUid]
    end

    subgraph Transport
        HTTP[CurlHttpClient\nGET / POST]
        TLS[TlsContext\nITLSContextProvider]
        HTTP -->|uses| TLS
    end

    subgraph Crypto
        PKCS7[PKCS7Decoder\nextractCertificates]
        CSR[CSRBuilder\ngenerateCSR\ngenerateCSRFromExistingKey]
    end

    subgraph Trust
        TSM[TrustStoreManager\ninstall / rehash]
    end

    subgraph EST
        CA[CACertsService\nGET /cacerts]
        EN[EnrollmentService\nPOST /simpleenroll]
        RE[ReEnrollService\nPOST /reenroll\nneedsReenroll]
    end

    subgraph Storage["Device Storage"]
        CERT["/etc/ssl/device/device.crt"]
        KEY["/etc/ssl/device/device.key"]
        SERIAL["/etc/ssl/device/device.serial"]
        CAPATH["/usr/ssl/certs/"]
    end

    subgraph Server["EST Server\nprovisioning.local:8443"]
        SRV_CA["GET /cacerts"]
        SRV_EN["POST /simpleenroll"]
        SRV_RE["POST /reenroll"]
    end

    CA -->|IHttpClient| HTTP
    EN -->|IHttpClient| HTTP
    RE -->|IHttpClient| HTTP

    CA --> PKCS7
    EN --> PKCS7
    RE --> PKCS7

    CA --> TSM
    EN --> TSM

    TSM --> CAPATH
    EN --> CERT
    RE --> CERT
    CSR --> KEY

    HTTP -->|HTTPS| SRV_CA
    HTTP -->|HTTPS| SRV_EN
    HTTP -->|mTLS| SRV_RE

    SRV_EN -.->|X-Device-Serial header| SERIAL
    SRV_RE -.->|X-Device-Serial header| SERIAL
```

## State Machine

```mermaid
stateDiagram-v2
    [*] --> detect

    detect --> MissingKeyAndCert : key ∧ cert absent
    detect --> MissingKey        : key absent
    detect --> MissingCert       : cert absent
    detect --> CorruptKey        : PEM_read_PrivateKey fails
    detect --> CorruptCert       : PEM_read_X509 fails
    detect --> CertKeyMismatch   : EVP_PKEY_eq fails
    detect --> InvalidSystemTime : clock invalid
    detect --> MissingBootstrapCA: no CA in trust store
    detect --> Valid             : all checks pass

    MissingKeyAndCert --> FullEnroll
    MissingKey        --> FullEnroll
    MissingCert       --> FullEnroll
    CorruptKey        --> FullEnroll
    CorruptCert       --> FullEnroll
    CertKeyMismatch   --> FullEnroll

    InvalidSystemTime  --> Abort
    MissingBootstrapCA --> Abort

    Valid --> ReEnroll : expiry ≤ 5 days\nor testMode
    Valid --> None     : cert healthy

    FullEnroll --> [*] : exit 0
    ReEnroll   --> [*] : exit 0
    Abort      --> [*] : exit 1
    None       --> [*] : exit 0
```

## TLS Context Lifecycle

```mermaid
sequenceDiagram
    participant main
    participant CurlHttpClient
    participant Server

    main->>CurlHttpClient: init with TlsContext("", "", CA_PATH)
    note over CurlHttpClient: no client cert (server-auth only)

    main->>main: DeviceStateManager::detect()

    alt state == Valid
        main->>CurlHttpClient: setTlsContext(cert, key, CA_PATH)
        note over CurlHttpClient: mTLS enabled for /reenroll
    end

    alt FullEnroll path
        CurlHttpClient->>Server: GET /cacerts (no client cert)
        CurlHttpClient->>Server: POST /simpleenroll (no client cert)
    else ReEnroll path
        CurlHttpClient->>Server: GET /cacerts (no client cert)
        CurlHttpClient->>Server: POST /reenroll (mTLS)
    else ReEnroll fallback
        main->>CurlHttpClient: setTlsContext("", "", CA_PATH)
        note over CurlHttpClient: clear mTLS for /simpleenroll
        CurlHttpClient->>Server: POST /simpleenroll (no client cert)
    end
```
