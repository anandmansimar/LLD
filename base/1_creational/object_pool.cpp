#include <iostream>
#include <vector>
#include <memory>


class Connection {
public:
    void execute() { std::cout << "Executing query ..." << std::endl; }
};

class ConnectionPool {
protected:
    std::vector<std::unique_ptr<Connection>> pool;

public:
    ConnectionPool(const size_t size) {
        for (int index = 0 ; index < size ; ++index) {
            pool.push_back(std::make_unique<Connection>());
        }
    }

    std::unique_ptr<Connection> acquire() {
        if (pool.empty()) {
            std::cout << "Object pool empty" << std::endl;
            return nullptr;
        }

        auto connection = std::move(pool.back());
        pool.pop_back();

        return connection;
    }

    void release(std::unique_ptr<Connection> connection) {
        if (connection) {
            pool.push_back(std::move(connection));
        }
    }
};

int main()
{
    ConnectionPool pool(2);

    auto conn1 = pool.acquire();
    auto conn2 = pool.acquire();
    auto conn3 = pool.acquire();

    if (conn1) { conn1->execute(); } else { std::cout << "Cannot find conn1" << std::endl; }
    if (conn2) { conn2->execute(); } else { std::cout << "Cannot find conn2" << std::endl; }
    if (conn3) { conn3->execute(); } else { std::cout << "Cannot find conn3" << std::endl; }



    return 0;
}
