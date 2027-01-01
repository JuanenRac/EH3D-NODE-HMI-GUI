// =============================================================================
// EH3D-NODE-HMI-GUI - tests/host_idf/esp_http_client.h
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// A stand-in of esp_http_client for the host test of main/server_link.cpp: the calls that file makes, answered from a script and written down. No socket is opened.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>

typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL (-1)

enum esp_http_client_method_t { HTTP_METHOD_GET, HTTP_METHOD_POST, HTTP_METHOD_PUT, HTTP_METHOD_DELETE };
enum esp_http_client_transport_t { HTTP_TRANSPORT_UNKNOWN, HTTP_TRANSPORT_OVER_TCP, HTTP_TRANSPORT_OVER_SSL };
enum esp_http_client_event_id_t { HTTP_EVENT_ERROR, HTTP_EVENT_ON_HEADER };

struct esp_http_client_event_t {
    esp_http_client_event_id_t event_id;
    void* user_data;
    char* header_key;
    char* header_value;
};

struct esp_http_client_config_t {
    const char* host;
    int port;
    const char* path;
    esp_http_client_transport_t transport_type;
    esp_err_t (*event_handler)(esp_http_client_event_t*);
    void* user_data;
    esp_err_t (*crt_bundle_attach)(void*);
    bool skip_cert_common_name_check;
    int timeout_ms;
    esp_http_client_method_t method;
};

namespace idf {

/// What the server does in one try.
struct Reply {
    bool init_ok = true;
    bool open_ok = true;
    int write_short = 0;  // bytes that are not written
    bool headers = true;  // false: no headers in time
    int status = 200;
    std::string body;
    bool complete = true;
    bool read_error = false;
    std::string etag_name;  // the name as the server writes it, empty: no such header
    std::string etag;
};

/// What the screen did in one try.
struct Sent {
    std::string host, path, body;
    int port = 0;
    int timeout_ms = 0;
    int announced = -1;
    esp_http_client_method_t method = HTTP_METHOD_GET;
    esp_http_client_transport_t transport = HTTP_TRANSPORT_UNKNOWN;
    esp_err_t (*attach)(void*) = nullptr;
    bool skip_name = false;
    std::map<std::string, std::string> headers;
    bool closed = false;
    bool cleaned = false;
};

inline std::deque<Reply> replies;
inline std::vector<Sent> sent;

}  // namespace idf

struct esp_http_client {
    esp_http_client_config_t cfg;
    idf::Reply reply;
    std::size_t index;
    std::size_t read_at;
};
typedef esp_http_client* esp_http_client_handle_t;

inline esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t* cfg) {
    idf::Reply reply;
    reply.open_ok = false;  // a try the script does not expect finds nobody
    if (!idf::replies.empty()) {
        reply = idf::replies.front();
        idf::replies.pop_front();
    }
    idf::Sent s;
    s.host = cfg->host;
    s.path = cfg->path;
    s.port = cfg->port;
    s.timeout_ms = cfg->timeout_ms;
    s.method = cfg->method;
    s.transport = cfg->transport_type;
    s.attach = cfg->crt_bundle_attach;
    s.skip_name = cfg->skip_cert_common_name_check;
    idf::sent.push_back(s);
    if (!reply.init_ok) return nullptr;
    return new esp_http_client{*cfg, reply, idf::sent.size() - 1, 0};
}

inline esp_err_t esp_http_client_set_header(esp_http_client_handle_t c, const char* name, const char* value) {
    idf::sent[c->index].headers[name] = value;
    return ESP_OK;
}

inline esp_err_t esp_http_client_open(esp_http_client_handle_t c, int length) {
    idf::sent[c->index].announced = length;
    return c->reply.open_ok ? ESP_OK : ESP_FAIL;
}

inline int esp_http_client_write(esp_http_client_handle_t c, const char* data, int length) {
    const int written = length - c->reply.write_short;
    idf::sent[c->index].body.append(data, static_cast<std::size_t>(written));
    return written;
}

inline std::int64_t esp_http_client_fetch_headers(esp_http_client_handle_t c) {
    if (!c->reply.headers) return -1;
    if (!c->reply.etag_name.empty()) {
        std::string name = c->reply.etag_name;
        std::string value = c->reply.etag;
        esp_http_client_event_t event = {HTTP_EVENT_ON_HEADER, c->cfg.user_data, &name[0], &value[0]};
        c->cfg.event_handler(&event);
    }
    return static_cast<std::int64_t>(c->reply.body.size());
}

inline int esp_http_client_get_status_code(esp_http_client_handle_t c) { return c->reply.headers ? c->reply.status : -1; }

inline int esp_http_client_read(esp_http_client_handle_t c, char* buffer, int length) {
    const std::size_t left = c->reply.body.size() - c->read_at;
    const std::size_t n = left < static_cast<std::size_t>(length) ? left : static_cast<std::size_t>(length);
    if (n == 0) return c->reply.read_error ? -1 : 0;
    std::memcpy(buffer, c->reply.body.data() + c->read_at, n);
    c->read_at += n;
    return static_cast<int>(n);
}

inline bool esp_http_client_is_complete_data_received(esp_http_client_handle_t c) { return c->reply.complete; }

inline esp_err_t esp_http_client_close(esp_http_client_handle_t c) {
    idf::sent[c->index].closed = true;
    return ESP_OK;
}

inline esp_err_t esp_http_client_cleanup(esp_http_client_handle_t c) {
    idf::sent[c->index].cleaned = true;
    delete c;
    return ESP_OK;
}
