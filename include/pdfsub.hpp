/*
 * pdfsub-cpp — Modern C++ wrapper around libpdfsub.
 *
 * Header-only (depends on libpdfsub). Targets Qt / wxWidgets desktop apps,
 * game engines, fintech / quant code, and scientific data pipelines.
 *
 * Quickstart:
 *
 *     #include <pdfsub.hpp>
 *
 *     pdfsub::Client client(std::getenv("PDFSUB_API_KEY"));
 *
 *     auto pdf = client.convert().pdf(R"({"source":{"url":"https://example.com"}})");
 *     std::ofstream out("out.pdf", std::ios::binary);
 *     out.write(reinterpret_cast<const char*>(pdf.data()), pdf.size());
 *
 * Docs: https://pdfsub.com/api/docs
 */

#ifndef PDFSUB_HPP
#define PDFSUB_HPP

#include <pdfsub.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pdfsub {

inline std::string version() { return PDFSUB_VERSION_STRING; }

// Single exception type thrown for any failure (transport / API / parse).
class Error : public std::runtime_error {
public:
    Error(int code,
          int status,
          std::string api_code,
          std::string message,
          std::optional<std::string> request_id,
          std::optional<int> retry_after_seconds)
        : std::runtime_error(std::move(message)),
          code_(code),
          status_(status),
          api_code_(std::move(api_code)),
          request_id_(std::move(request_id)),
          retry_after_seconds_(retry_after_seconds) {}

    int code() const noexcept { return code_; }
    int status() const noexcept { return status_; }
    const std::string& api_code() const noexcept { return api_code_; }
    const std::optional<std::string>& request_id() const noexcept { return request_id_; }
    std::optional<int> retry_after_seconds() const noexcept { return retry_after_seconds_; }

private:
    int code_;
    int status_;
    std::string api_code_;
    std::optional<std::string> request_id_;
    std::optional<int> retry_after_seconds_;
};

namespace detail {

inline void check(pdfsub_error_t err) {
    if (err.code == PDFSUB_OK) {
        pdfsub_error_free(&err);
        return;
    }
    std::string msg = err.message ? err.message : "PDFSub error";
    std::string api_code = err.api_code ? err.api_code : "";
    std::optional<std::string> req_id;
    if (err.request_id) req_id = err.request_id;
    std::optional<int> retry;
    if (err.retry_after_seconds > 0) retry = err.retry_after_seconds;
    int status = err.status_code;
    int code = (int) err.code;
    pdfsub_error_free(&err);
    throw Error(code, status, std::move(api_code), std::move(msg), std::move(req_id), retry);
}

struct StringFree {
    void operator()(char* s) const noexcept { pdfsub_string_free(s); }
};

inline std::string take_string(char* s) {
    if (!s) return {};
    std::string out(s);
    pdfsub_string_free(s);
    return out;
}

inline std::vector<std::uint8_t> take_buffer(pdfsub_buffer_t& buf) {
    std::vector<std::uint8_t> out;
    if (buf.size > 0) out.assign(buf.data, buf.data + buf.size);
    pdfsub_buffer_free(&buf);
    return out;
}

} // namespace detail

class Convert;
class Templates;
class Jobs;
class WebhookSecrets;

class Client {
public:
    struct Options {
        std::string base_url;
        long timeout_seconds = 60;
        int max_retries = 3;
        std::string user_agent;
    };

    explicit Client(std::string_view api_key, const Options& options = {})
        : client_(make_client(api_key, options)) {
        if (!client_) {
            throw std::invalid_argument("pdfsub: failed to create client (api_key empty?)");
        }
    }

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    Client(Client&& other) noexcept : client_(other.client_) { other.client_ = nullptr; }
    Client& operator=(Client&& other) noexcept {
        if (this != &other) {
            if (client_) pdfsub_client_free(client_);
            client_ = other.client_;
            other.client_ = nullptr;
        }
        return *this;
    }
    ~Client() { if (client_) pdfsub_client_free(client_); }

    inline Convert convert();
    inline Templates templates();
    inline Jobs jobs();
    inline WebhookSecrets webhook_secrets();

    static bool verify_webhook(const std::uint8_t* body, std::size_t body_len,
                                std::string_view signature, std::string_view secret) {
        std::string sig(signature);
        std::string sec(secret);
        return pdfsub_verify_webhook(body, body_len, sig.c_str(), sec.c_str()) == 1;
    }

    pdfsub_client_t* raw() { return client_; }

private:
    pdfsub_client_t* client_;

    static pdfsub_client_t* make_client(std::string_view api_key, const Options& options) {
        std::string key(api_key);
        pdfsub_client_options_t opts{};
        if (!options.base_url.empty()) opts.base_url = options.base_url.c_str();
        opts.timeout_seconds = options.timeout_seconds;
        opts.max_retries = options.max_retries;
        if (!options.user_agent.empty()) opts.user_agent = options.user_agent.c_str();
        return pdfsub_client_new(key.c_str(), &opts);
    }
};

class Convert {
public:
    explicit Convert(Client& c) : c_(c) {}

    std::vector<std::uint8_t> pdf(std::string_view params_json) {
        pdfsub_buffer_t out{};
        detail::check(pdfsub_convert_pdf(c_.raw(), std::string(params_json).c_str(), &out));
        return detail::take_buffer(out);
    }
    std::vector<std::uint8_t> image(std::string_view params_json) {
        pdfsub_buffer_t out{};
        detail::check(pdfsub_convert_image(c_.raw(), std::string(params_json).c_str(), &out));
        return detail::take_buffer(out);
    }
    std::string text(std::string_view params_json) {
        char* out = nullptr;
        detail::check(pdfsub_convert_text(c_.raw(), std::string(params_json).c_str(), &out));
        return detail::take_string(out);
    }
    std::string markdown(std::string_view params_json) {
        char* out = nullptr;
        detail::check(pdfsub_convert_markdown(c_.raw(), std::string(params_json).c_str(), &out));
        return detail::take_string(out);
    }

private:
    Client& c_;
};

class Templates {
public:
    explicit Templates(Client& c) : c_(c) {}

    std::string list() {
        char* out = nullptr;
        detail::check(pdfsub_templates_list(c_.raw(), &out));
        return detail::take_string(out);
    }
    std::string create(std::string_view params_json) {
        char* out = nullptr;
        detail::check(pdfsub_templates_create(c_.raw(), std::string(params_json).c_str(), &out));
        return detail::take_string(out);
    }
    std::string get(std::string_view id) {
        char* out = nullptr;
        detail::check(pdfsub_templates_get(c_.raw(), std::string(id).c_str(), &out));
        return detail::take_string(out);
    }
    std::string update(std::string_view id, std::string_view params_json) {
        char* out = nullptr;
        detail::check(pdfsub_templates_update(c_.raw(), std::string(id).c_str(), std::string(params_json).c_str(), &out));
        return detail::take_string(out);
    }
    void remove(std::string_view id) {
        detail::check(pdfsub_templates_delete(c_.raw(), std::string(id).c_str()));
    }

private:
    Client& c_;
};

class Jobs {
public:
    explicit Jobs(Client& c) : c_(c) {}

    std::string get(std::string_view id) {
        char* out = nullptr;
        detail::check(pdfsub_jobs_get(c_.raw(), std::string(id).c_str(), &out));
        return detail::take_string(out);
    }

private:
    Client& c_;
};

class WebhookSecrets {
public:
    explicit WebhookSecrets(Client& c) : c_(c) {}

    std::string list() {
        char* out = nullptr;
        detail::check(pdfsub_webhook_secrets_list(c_.raw(), &out));
        return detail::take_string(out);
    }
    std::string create(std::string_view params_json) {
        char* out = nullptr;
        detail::check(pdfsub_webhook_secrets_create(c_.raw(), std::string(params_json).c_str(), &out));
        return detail::take_string(out);
    }
    void remove(std::string_view id) {
        detail::check(pdfsub_webhook_secrets_delete(c_.raw(), std::string(id).c_str()));
    }

private:
    Client& c_;
};

inline Convert Client::convert() { return Convert(*this); }
inline Templates Client::templates() { return Templates(*this); }
inline Jobs Client::jobs() { return Jobs(*this); }
inline WebhookSecrets Client::webhook_secrets() { return WebhookSecrets(*this); }

} // namespace pdfsub

#endif // PDFSUB_HPP
