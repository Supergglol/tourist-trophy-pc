    // Per-session EE exception vectors installed by the PAL SDK.
    // The guest maintains a separate user callback table at 0x5a7de8.
    uint32_t palRefillVector[4]{};
    uint32_t palCommonVector[14]{};
