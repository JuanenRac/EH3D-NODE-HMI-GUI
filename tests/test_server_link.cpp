// =============================================================================
// EH3D-NODE-HMI-GUI - tests/test_server_link.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// main/server_link.cpp itself, over the stand-ins of tests/host_idf: what one request puts on the wire, what is tried again, what ends a call, and the login.
#include <cstdio>
#include <string>
#include <vector>

#include "esp_http_client.h"
#include "freertos/task.h"
#include "mbedtls/ssl.h"

#include "../core/server_errors.hpp"
#include "../core/session.hpp"
#include "../core/settings_contract.hpp"
#include "../main/server_link.hpp"
#include "../main/tls_pin.hpp"

static int failures = 0;
#define CHECK(c)                                                  \
    do {                                                          \
        if (!(c)) {                                               \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);      \
            ++failures;                                           \
        }                                                         \
    } while (0)

namespace {

hmi::Settings settings() {
    hmi::Settings s;
    s.server_host = "192.168.1.20";
    s.server_port = 18200;
    s.token = "static-token-123";
    s.server_timeout_s = 7;
    s.server_retries = 2;
    return s;
}

idf::Reply answer(int status, const std::string& body = "{}") {
    idf::Reply r;
    r.status = status;
    r.body = body;
    return r;
}

idf::Reply nobody() {
    idf::Reply r;
    r.open_ok = false;
    return r;
}

idf::Reply cut() {
    idf::Reply r = answer(200, "{\"a\":");
    r.complete = false;
    return r;
}

void script(std::initializer_list<idf::Reply> replies) {
    idf::replies.assign(replies.begin(), replies.end());
    idf::sent.clear();
    idf::waits.clear();
}

struct Result {
    bool ok;
    hmi::Response response;
    hmi::CallError error;
};

Result ask(const hmi::Settings& s, const hmi::Request& r, int retries = -1) {
    Result out{false, hmi::Response(), hmi::CallError::None};
    out.ok = srvlink::call(s, r, out.response, out.error, 0, retries);
    return out;
}

std::string header(std::size_t i, const char* name) {
    if (i >= idf::sent.size()) return "<no try>";
    const auto at = idf::sent[i].headers.find(name);
    return at == idf::sent[i].headers.end() ? "" : at->second;
}

void before_the_health_check() {
    const hmi::Settings s = settings();
    script({answer(200)});
    const Result silent = ask(s, hmi::fleet_request());  // nobody is known to be the server yet
    CHECK(!silent.ok && silent.error == hmi::CallError::NoAnswer && idf::sent.empty());
    const Result health = ask(s, hmi::health_request());
    CHECK(health.ok && idf::sent.size() == 1 && header(0, "Authorization").empty());

    hmi::Settings none = s;
    none.server_host.clear();
    script({answer(200)});
    const Result no_server = ask(none, hmi::health_request());
    CHECK(!no_server.ok && no_server.error == hmi::CallError::NoServer && idf::sent.empty());

    srvlink::set_verdict(hmi::Health::NotEh3d);  // something else answers there: only the stop still goes
    script({answer(200)});
    CHECK(!ask(s, hmi::fleet_request()).ok && idf::sent.empty());
    CHECK(ask(s, hmi::machine_stop_request("m1")).ok && idf::sent.size() == 1);
    CHECK(header(0, "Authorization") == "Bearer static-token-123");
}

void what_goes_on_the_wire() {
    const hmi::Settings s = settings();
    srvlink::set_verdict(hmi::Health::Ok);
    srvlink::set_client("screen-test/1.0");

    idf::Reply tagged = answer(200, "{\"machines\":[]}");
    tagged.etag_name = "eTaG";
    tagged.etag = "\"v2\"";
    script({tagged});
    hmi::Response r;
    hmi::CallError error = hmi::CallError::Broke;
    std::string etag = "old";
    CHECK(srvlink::call(s, hmi::fleet_request(), r, error, 0, -1, "\"v1\"", &etag));
    CHECK(error == hmi::CallError::None && r.status == 200 && r.body == "{\"machines\":[]}" && etag == "\"v2\"");
    CHECK(idf::sent.size() == 1);
    if (idf::sent.size() == 1) {
        const idf::Sent& t = idf::sent[0];
        CHECK(t.host == "192.168.1.20" && t.port == 18200 && t.path == "/api/v1/fleet" && t.method == HTTP_METHOD_GET);
        CHECK(t.transport == HTTP_TRANSPORT_OVER_TCP && t.attach == nullptr && t.timeout_ms == 7000 && t.announced == 0);
        CHECK(t.closed && t.cleaned);
    }
    CHECK(header(0, "Authorization") == "Bearer static-token-123" && header(0, "If-None-Match") == "\"v1\"");
    CHECK(header(0, "User-Agent") == "screen-test/1.0" && header(0, "X-EH3D-Client") == "screen-test/1.0" && header(0, "Content-Type").empty());

    // what is not a tag is neither sent nor kept
    idf::Reply odd = answer(200);
    odd.etag_name = "ETag";
    odd.etag = "not a tag";
    script({odd});
    CHECK(srvlink::call(s, hmi::fleet_request(), r, error, 0, -1, "junk", &etag) && etag.empty() && header(0, "If-None-Match").empty());

    script({answer(200)});
    CHECK(ask(s, hmi::job_start_request("j1")).ok);
    CHECK(idf::sent.size() == 1 && idf::sent[0].method == HTTP_METHOD_POST && idf::sent[0].body == "{}" && idf::sent[0].announced == 2);
    CHECK(header(0, "Content-Type") == "application/json");
}

void what_is_tried_again() {
    const hmi::Settings s = settings();

    script({cut(), cut(), cut()});
    const Result broke = ask(s, hmi::fleet_request());
    CHECK(!broke.ok && broke.error == hmi::CallError::Broke && idf::sent.size() == 3);
    CHECK((idf::waits == std::vector<TickType_t>{200, 400}));

    script({cut(), answer(200)});  // a POST that broke may have been done: never twice
    const Result post = ask(s, hmi::job_start_request("j1"));
    CHECK(!post.ok && post.error == hmi::CallError::Broke && idf::sent.size() == 1);

    script({nobody(), answer(200)});  // nothing of it left: any method again
    CHECK(ask(s, hmi::job_start_request("j1")).ok && idf::sent.size() == 2);

    script({answer(503), answer(200)});
    const Result busy = ask(s, hmi::fleet_request());
    CHECK(busy.ok && busy.response.status == 200 && idf::sent.size() == 2);

    idf::Reply half = answer(200);
    half.write_short = 1;
    script({half});
    CHECK(ask(s, hmi::job_start_request("j1")).error == hmi::CallError::Send && idf::sent.size() == 1);

    idf::Reply mute = answer(200);
    mute.headers = false;
    script({mute});
    const Result deaf = ask(s, hmi::fleet_request(), 0);
    CHECK(!deaf.ok && deaf.error == hmi::CallError::Broke && deaf.response.status == 0);

    idf::Reply broken = answer(200);
    broken.read_error = true;
    script({broken});
    CHECK(ask(s, hmi::fleet_request(), 0).error == hmi::CallError::Broke);

    idf::Reply no_client = answer(200);
    no_client.init_ok = false;
    script({no_client, answer(200)});
    CHECK(ask(s, hmi::fleet_request()).error == hmi::CallError::Client && idf::sent.size() == 1);
}

void answers_too_long() {
    const hmi::Settings s = settings();
    script({answer(200, std::string(256u * 1024u, 'x'))});
    CHECK(ask(s, hmi::fleet_request()).ok);
    script({answer(200, std::string(256u * 1024u + 1u, 'x')), answer(200)});
    const Result big = ask(s, hmi::fleet_request());
    CHECK(!big.ok && big.error == hmi::CallError::TooLong && idf::sent.size() == 1);
    script({answer(200, std::string(300u * 1024u, 'x'))});  // the contract of the settings has its own limit
    CHECK(ask(s, hmi::Request{"GET", hmi::kContractPath, ""}).ok);
}

void given_up() {
    const hmi::Settings s = settings();
    hmi::Response r;
    hmi::CallError error = hmi::CallError::Broke;
    script({answer(200)});
    CHECK(!srvlink::call(s, hmi::fleet_request(), r, error, 0, -1, "", nullptr, [] { return true; }));
    CHECK(error == hmi::CallError::None && idf::sent.empty());

    int asked = 0;
    const auto after_one = [&asked] { return ++asked > 1; };
    script({nobody(), answer(200)});
    CHECK(!srvlink::call(s, hmi::fleet_request(), r, error, 0, -1, "", nullptr, after_one));
    CHECK(error == hmi::CallError::None && idf::sent.size() == 1);  // it never connected
    asked = 0;
    script({cut(), answer(200)});
    CHECK(!srvlink::call(s, hmi::fleet_request(), r, error, 0, -1, "", nullptr, after_one));
    CHECK(error == hmi::CallError::Broke && idf::sent.size() == 1);
}

void https_with_the_pinned_key() {
    hmi::Settings s = settings();
    s.server_tls = true;
    srvlink::set_pin("the-pin-of-the-file");
    script({answer(200)});
    CHECK(ask(s, hmi::fleet_request()).ok && idf::sent.size() == 1);
    if (idf::sent.size() != 1 || idf::sent[0].attach == nullptr) {
        CHECK(false);
        return;
    }
    CHECK(idf::sent[0].transport == HTTP_TRANSPORT_OVER_SSL && idf::sent[0].skip_name);
    mbedtls_ssl_config conf;
    CHECK(idf::sent[0].attach(&conf) == ESP_OK);
    CHECK(conf.authmode == MBEDTLS_SSL_VERIFY_REQUIRED && conf.verify == &hmi::verify_pinned_chain && conf.context != nullptr);
    if (conf.context != nullptr) CHECK(*static_cast<const std::string*>(conf.context) == "the-pin-of-the-file");
}

void the_login() {
    hmi::Settings s = settings();
    s.server_user = "operator";
    s.server_password = "secret-password";
    const std::string good = "{\"token\":\"login-token-abc\",\"name\":\"op\",\"role\":\"operator\",\"app\":\"hmi\",\"session_id\":\"s1\",\"expires_s\":3600}";

    script({answer(401, "{\"error\":\"invalid_credentials\"}"), answer(200, good)});
    CHECK(!srvlink::keep_login(s, 1000).empty() && !srvlink::logged_in());
    CHECK(idf::sent.size() == 1 && idf::sent[0].path == "/api/v1/auth/login" && header(0, "Authorization").empty());  // once, and without a token
    CHECK(srvlink::keep_login(s, 2000).empty() && idf::sent.size() == 1);                                            // it waits

    script({answer(401, "{\"error\":\"totp_required\"}")});
    srvlink::keep_login(s, 31000);
    CHECK(srvlink::code_asked() && !srvlink::code_ready() && idf::sent.size() == 1);
    CHECK(srvlink::keep_login(s, 32000).empty() && idf::sent.size() == 1);  // nothing goes without the code
    srvlink::give_code("012345");
    CHECK(srvlink::code_ready());
    script({answer(200, good)});
    CHECK(srvlink::keep_login(s, 33000).empty() && srvlink::logged_in() && srvlink::role() == "operator");
    CHECK(idf::sent.size() == 1 && idf::sent[0].body.find("\"code\":\"012345\"") != std::string::npos);

    script({answer(200)});
    CHECK(ask(s, hmi::fleet_request()).ok && header(0, "Authorization") == "Bearer login-token-abc");

    script({answer(200, "{\"expires_s\":3600}")});
    CHECK(srvlink::keep_login(s, 33000u + 2800000u).empty() && srvlink::logged_in());
    CHECK(idf::sent.size() == 1 && idf::sent[0].path == "/api/v1/auth/refresh");

    script({answer(401)});  // the server no longer knows the token: forgotten at once
    CHECK(ask(s, hmi::fleet_request()).ok && !srvlink::logged_in() && srvlink::role().empty());

    script({answer(200, good), answer(200)});
    srvlink::keep_login(s, 3000000);
    CHECK(srvlink::logged_in());
    srvlink::logout(s);
    CHECK(!srvlink::logged_in() && idf::sent.size() == 2 && idf::sent[1].path == "/api/v1/auth/logout" && header(1, "Authorization") == "Bearer login-token-abc");
    srvlink::logout(s);
    CHECK(idf::sent.size() == 2);
}

}  // namespace

int main() {
    before_the_health_check();  // the first one: the link starts knowing nothing
    what_goes_on_the_wire();
    what_is_tried_again();
    answers_too_long();
    given_up();
    https_with_the_pinned_key();
    the_login();
    if (failures != 0) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("server_link: all checks passed\n");
    return 0;
}
