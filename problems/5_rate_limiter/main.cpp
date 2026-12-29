#include <iostream>
#include <string>
#include <cstdint>
#include <memory>
#include <chrono>
#include <unordered_map>
#include <queue>
#include <stdexcept>
#include <thread>
#include <mutex>


class NetworkConfig {
private:
    std::string ip_address;
    uint64_t port;

public:
    explicit NetworkConfig(std::string ip_address, const uint64_t port)
        : ip_address(std::move(ip_address))
        , port(port)
    {}

    const std::string& get_ip_address() const { return ip_address; }
    const uint64_t get_port() const { return port; }
};

class User {
private:
    uint64_t user_id;
    std::string user_name;
    std::string country;
    std::unique_ptr<NetworkConfig> user_network_config;

public:
    User(const uint64_t user_id, std::string user_name,
            std::string country, std::unique_ptr<NetworkConfig> user_network_config)
        : user_id(user_id)
        , user_name(std::move(user_name))
        , country(std::move(country))
        , user_network_config(std::move(user_network_config))
    {}

    const uint64_t get_user_id() const { return user_id; }
    const std::string& get_user_name() const { return user_name; }
    const std::string& get_user_country() const { return country; }
    const std::unique_ptr<NetworkConfig>& get_user_network_config() const {
        return user_network_config;
    }
};

class RateLimitingBaseStrategy {
public:
    virtual ~RateLimitingBaseStrategy() = default;

    virtual bool validate_request(const uint64_t user_id) = 0;
};

class PerUserRateLimitingStrategy : public RateLimitingBaseStrategy {
private:
    using Clock = std::chrono::steady_clock;

    uint64_t max_requests = 0;
    std::chrono::seconds window_size;

    std::unordered_map<uint64_t, std::queue<Clock::time_point>> user_map;

public:
    explicit PerUserRateLimitingStrategy(const uint64_t max_requests,
                                            const std::chrono::seconds window_size)
        : max_requests(max_requests)
        , window_size(window_size)
    {
        if (max_requests <= 0 || window_size <= std::chrono::seconds(0)) {
            throw std::invalid_argument("Cannot except 0 here");
        }
    }

    bool validate_request(const uint64_t user_id) {
        const auto now = Clock::now();
        auto& requests = user_map[user_id];

        while (!requests.empty() && (now - requests.front() >= window_size)) {
            requests.pop();
        }

        if (requests.size() >= max_requests) {
            return false;
        }

        requests.push(now);
        return true;
    }
};

class ServerTokenLimitingStrategy : public RateLimitingBaseStrategy {
private:
    using Clock = std::chrono::steady_clock;

    uint64_t max_tokens = 0;
    uint64_t curr_token_utilized = 0;

    const std::chrono::seconds window_size;
    Clock::time_point window_start;

public:
    ServerTokenLimitingStrategy(const uint64_t max_tokens,
                                    const std::chrono::seconds window_size)
        : max_tokens(max_tokens)
        , window_size(window_size)
        , window_start(Clock::now())
    {
        if (max_tokens <= 0 || window_size <= std::chrono::seconds(0)) {
            throw std::invalid_argument("Cannot have weird tokens");
        }
    }

    bool validate_request([[maybe_unused]] const uint64_t user_id) {
        const auto now = Clock::now();
        if (now - window_start >= window_size) {
            curr_token_utilized = 0;
            window_start = now;
        }

        if (curr_token_utilized >= max_tokens) {
            return false;
        }

        ++curr_token_utilized;
        return true;
    }
};

class Server {
private:
    uint64_t server_id;
    std::string country;
    std::unique_ptr<NetworkConfig> server_network_config;

    std::unique_ptr<RateLimitingBaseStrategy> strategy;

    std::mutex mtx;

public:
    explicit Server(const uint64_t server_id, std::string country,
                        std::unique_ptr<NetworkConfig> server_network_config)
        : server_id(server_id)
        , country(std::move(country))
        , server_network_config(std::move(server_network_config))
    {}

    // setters
    void set_strategy(std::unique_ptr<RateLimitingBaseStrategy> strategy) {
        std::lock_guard<std::mutex> lock(mtx);
        this->strategy = std::move(strategy);
    }

    // getters
    const uint64_t get_server_id() const { return server_id; }
    const std::string& get_server_country() const { return country; }
    const std::unique_ptr<NetworkConfig>& get_server_network_config() const {
        return server_network_config;
    }

    // API
    bool process_request(const uint64_t user_id, const std::string& message) {
        {
            std::lock_guard<std::mutex> lock(mtx);

            if (strategy == nullptr) {
                std::cout << "Request validation staretegy required" << std::endl;
                return false;
            }

            if (!strategy->validate_request(user_id)) {
                std::cout << "[ERROR] Rate-limiting exceeded please try again after sometime" << std::endl;
                return false;
            }
        }

        std::cout << "[INFO] Request with message: " << message << " accepted by server" << std::endl;
        return true;
    }
};

class Network {
private:
    std::unordered_map<uint64_t, std::shared_ptr<Server>> servers_map;
    std::unordered_map<uint64_t, std::unique_ptr<User>> users_map;

    std::mutex mtx;

public:
    void add_users(std::unique_ptr<User> user) {
        std::lock_guard<std::mutex> lock(mtx);
        users_map.emplace(user->get_user_id(), std::move(user));
    }

    void add_servers(std::shared_ptr<Server> server) {
        std::lock_guard<std::mutex> lock(mtx);
        servers_map.emplace(server->get_server_id(), std::move(server));
    }

    bool send_data(const uint64_t user_id, const uint64_t server_id, const std::string& message) {
        std::shared_ptr<Server> server;
        {
            std::lock_guard<std::mutex> lock(mtx);

            if (!users_map.count(user_id)) {
                std::cout << "Cannot identify user over the network" << std::endl;
                return false;
            }

            if (!servers_map.count(server_id)) {
                std::cout << "Cannot identify server over the network" << std::endl;
                return false;
            }

            server = servers_map[server_id];
        }

        std::cout << "Processing request over the network" << std::endl;
        return server->process_request(user_id, message);
    }
};

int main() {
    Network network;

    // 1. Register users
    auto user1 = std::make_unique<User>(
        101, "Alice", "IN", std::make_unique<NetworkConfig>("10.0.0.1", 5001)
    );
    auto user2 = std::make_unique<User>(
        102, "Bob", "US", std::make_unique<NetworkConfig>("10.0.0.2", 5002)
    );

    network.add_users(std::move(user1));
    network.add_users(std::move(user2));

    // 2. Register servers
    auto server1 = std::make_unique<Server>(
        1, "IN",
        std::make_unique<NetworkConfig>("192.168.1.10", 8080)
    );
    auto server2 = std::make_unique<Server>(
        2, "US",
        std::make_unique<NetworkConfig>("192.168.1.20", 8080)
    );

    network.add_servers(std::move(server1));
    network.add_servers(std::move(server2));

    // 3. Unknown user / unknown server checks
    std::cout << "\n--- Unknown ID checks ---\n";
    network.send_data(999, 1, "Hello from unknown user");
    network.send_data(101, 999, "Hello to unknown server");

    // 4. Request before attaching a strategy
    std::cout << "\n--- Missing strategy check ---\n";
    network.send_data(101, 1, "Before strategy is set");

    // 5. Attach per-user rate limiter: max 3 requests per 2 seconds
    auto strategy = std::make_unique<PerUserRateLimitingStrategy>(
        3, std::chrono::seconds(2)
    );
    // Retrieve server1 via a small helper or set before moving into Network:
    // Since Network currently doesn't expose a server getter, create/configure
    // a server before add_servers(), or add a get_server() method on Network.
    Network configured_network;
    configured_network.add_users(std::make_unique<User>(
        101, "Alice", "IN", std::make_unique<NetworkConfig>("10.0.0.1", 5001)
    ));
    configured_network.add_users(std::make_unique<User>(
        102, "Bob", "US", std::make_unique<NetworkConfig>("10.0.0.2", 5002)
    ));

    auto rate_limited_server = std::make_unique<Server>(
        1, "IN", std::make_unique<NetworkConfig>("192.168.1.10", 8080)
    );
    rate_limited_server->set_strategy(std::move(strategy));
    configured_network.add_servers(std::move(rate_limited_server));

    // 6. Burst traffic for User 101 (3 allowed, 4th blocked)
    std::cout << "\n--- Burst requests for User 101 ---\n";
    for (int i = 1; i <= 4; ++i) {
        configured_network.send_data(101, 1, "msg #" + std::to_string(i));
    }

    // 7. Independent quota for User 102
    std::cout << "\n--- Independent quota for User 102 ---\n";
    configured_network.send_data(102, 1, "bob msg #1");
    configured_network.send_data(102, 1, "bob msg #2");

    // 8. Wait for window to expire, then retry User 101
    std::cout << "\n--- Waiting 2.1s for rate-limit window to reset ---\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(2100));
    configured_network.send_data(101, 1, "msg after window reset");

    // 9. Invalid strategy constructor check
    std::cout << "\n--- Invalid strategy check ---\n";
    try {
        PerUserRateLimitingStrategy invalid(0, std::chrono::seconds(1));
    } catch (const std::invalid_argument& ex) {
        std::cout << "Caught expected error: " << ex.what() << '\n';
    }

    return 0;
}
