#include <iostream>
#include <string>

// Services
class MySQL {
public:
    void execute_insert(const std::string& query) {
        std::cout << "[MySQL]: Executing Insert query -> " << query << std::endl;
    }
};

class MongoDB {
public:
    void save_document(const std::string& query) {
        std::cout << "[MongoDB]: Saving Document query -> " << query << std::endl;
    }
};

// Adapter Interface
class DatabaseAdaptor {
public:
    virtual void store_data(const std::string& id, const std::string& json_data) = 0;
};

// Adapter Implementations
class MySQLAdaptor : public DatabaseAdaptor {
private:
    MySQL* my_sql = nullptr;

public:
    MySQLAdaptor(MySQL* _db) : my_sql(_db) {}

    void store_data(const std::string& id ,const std::string& json_data) override {
        my_sql->execute_insert(json_data);
    }
};

class MongoDBAdaptor : public DatabaseAdaptor {
private:
    MongoDB* mongodb = nullptr;

public:
    MongoDBAdaptor(MongoDB* _db) : mongodb(_db) {}

    void store_data(const std::string& id ,const std::string& json_data) override {
        mongodb->save_document(json_data);
    }
};

int main()
{
    DatabaseAdaptor* db_adapter = new MySQLAdaptor(new MySQL());
    db_adapter->store_data("100", "{\"name\": \"John Doe\"}");

    return 0;
}
