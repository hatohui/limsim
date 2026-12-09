#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hatogin::save {

struct PgConfig {
    std::string host = "127.0.0.1";
    std::uint16_t port = 5432;
    std::string user = "limsim";
    std::string password = "limsim";
    std::string database = "limsim";
};

struct PgQueryResult {
    bool ok = false;
    std::vector<std::vector<std::string>> rows;
};

class PgClient {
  public:
    PgClient() = default;
    ~PgClient();

    PgClient(const PgClient&) = delete;
    PgClient& operator=(const PgClient&) = delete;
    PgClient(PgClient&&) = delete;
    PgClient& operator=(PgClient&&) = delete;

    bool connect(const PgConfig& config);
    [[nodiscard]] bool is_connected() const;
    [[nodiscard]] PgQueryResult query(const std::string& sql);
    void close();

  private:
    std::uintptr_t handle_ = 0;
    bool connected_ = false;

    bool send_all(const char* data, std::size_t size) const;
    bool recv_exact(char* buffer, std::size_t size) const;
    [[nodiscard]] bool send_startup(const PgConfig& config) const;
    [[nodiscard]] bool send_password(const std::string& password) const;
    bool read_frame(char& type, std::vector<char>& payload) const;
};

} // namespace hatogin::save
