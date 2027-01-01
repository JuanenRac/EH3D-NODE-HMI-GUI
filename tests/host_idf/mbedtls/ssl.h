// =============================================================================
// EH3D-NODE-HMI-GUI - tests/host_idf/mbedtls/ssl.h
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// A stand-in of the two calls of mbedtls/ssl.h that main/server_link.cpp makes, so that the host test can read what it asked for. The certificates are the real mbedTLS.
#pragma once

#include <cstdint>

#include "mbedtls/x509_crt.h"

#define MBEDTLS_SSL_VERIFY_REQUIRED 2

typedef int (*mbedtls_verify_fn)(void*, mbedtls_x509_crt*, int, std::uint32_t*);

struct mbedtls_ssl_config {
    int authmode = -1;
    mbedtls_verify_fn verify = nullptr;
    void* context = nullptr;
};

inline void mbedtls_ssl_conf_authmode(mbedtls_ssl_config* conf, int mode) { conf->authmode = mode; }
inline void mbedtls_ssl_conf_verify(mbedtls_ssl_config* conf, mbedtls_verify_fn verify, void* context) {
    conf->verify = verify;
    conf->context = context;
}
