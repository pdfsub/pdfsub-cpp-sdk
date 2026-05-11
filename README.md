# PDFSub C++ SDK (pdfsub-cpp)

[![License: Apache-2.0](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](LICENSE)

Modern C++ wrapper around [libpdfsub](https://github.com/pdfsub/pdfsub-c-sdk). Header-only, C++17+, RAII / exception-based error handling. Targets desktop apps (Qt / wxWidgets), game engines, fintech / quant code, and scientific data pipelines.

## Install

### vcpkg

```bash
vcpkg install pdfsub-cpp
```

### Conan

```bash
conan install pdfsub-cpp/0.1.0
```

### From source

```bash
git clone https://github.com/pdfsub/pdfsub-cpp-sdk
cd pdfsub-cpp-sdk
cmake -B build -S .
cmake --build build
sudo cmake --install build
```

Requires libpdfsub installed (the underlying C SDK — see <https://pdfsub.com/api/docs/sdks/c>).

## Quickstart

```cpp
#include <pdfsub.hpp>
#include <fstream>
#include <iostream>

int main() {
    pdfsub::Client client(std::getenv("PDFSUB_API_KEY"));

    try {
        auto pdf = client.convert().pdf(
            R"({"source":{"url":"https://example.com"},"format":"A4"})"
        );
        std::ofstream out("example.pdf", std::ios::binary);
        out.write(reinterpret_cast<const char*>(pdf.data()), pdf.size());
    } catch (const pdfsub::Error& e) {
        std::cerr << e.api_code() << " (" << e.status() << "): " << e.what() << "\n";
        return 1;
    }
}
```

## Endpoints

```cpp
auto pdf  = client.convert().pdf(params_json);   // std::vector<uint8_t>
auto png  = client.convert().image(params_json); // std::vector<uint8_t>
auto text = client.convert().text(params_json);  // std::string
auto md   = client.convert().markdown(params_json); // std::string

// Templates (params + responses are JSON strings; pair with nlohmann/json or RapidJSON)
auto tpl_json = client.templates().create(R"({"name":"Invoice","body":"<h1>..."})");

// Jobs
auto job_json = client.jobs().get(job_id);
```

## Webhook signature verification

```cpp
if (!pdfsub::Client::verify_webhook(body.data(), body.size(), signature, secret)) {
    return 401;
}
```

## Configuration

```cpp
pdfsub::Client::Options opts;
opts.base_url = "https://pdfsub.com/api/v1";
opts.timeout_seconds = 60;
opts.max_retries = 3;

pdfsub::Client client(api_key, opts);
```

## Memory + ownership

Everything is RAII. `pdfsub::Client` owns its underlying C resources and frees them on destruction. Buffers come back as `std::vector<uint8_t>`, strings as `std::string` — no manual free.

## Threading

Treat `pdfsub::Client` as **non-thread-safe**, same constraint as the underlying C client. Use one client per thread or guard a shared client with a mutex.

## Docs

- API reference: <https://pdfsub.com/api/docs>
- This SDK's reference page: <https://pdfsub.com/api/docs/sdks/cpp>
- C SDK (the underlying library): <https://pdfsub.com/api/docs/sdks/c>
- Pricing: <https://pdfsub.com/pricing#api>

## License

Apache-2.0
