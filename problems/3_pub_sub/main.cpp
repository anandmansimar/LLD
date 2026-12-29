#include <cstdint>
#include <iostream>
#include <list>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>


class Message {
private:
    std::string payload;

public:
    explicit Message(std::string payload)
        : payload(std::move(payload))
    {}

    const std::string& get_payload() const { return payload; }
};

class Subscriber {
public:
    virtual ~Subscriber() = default;
    
    virtual uint64_t get_subscriber_id() const = 0;
    virtual const std::string& get_subscriber_name() const = 0;
    
    virtual void on_message(const Message& message) const = 0;
};

class PrintSubscriber : public Subscriber {
private:
    uint64_t subscriber_id;
    std::string subscriber_name;

public:
    PrintSubscriber(const uint64_t subscriber_id, std::string name)
        : subscriber_id(subscriber_id)
        , subscriber_name(std::move(name))
    {}

    uint64_t get_subscriber_id() const override { return subscriber_id; }
    const std::string& get_subscriber_name() const override { return subscriber_name; }

    void on_message(const Message& message) const override {
        std::cout << "Subscriber [" << subscriber_name
                  << "] has been notified about message [" << message.get_payload() << "]\n";
    }
};

class Topic {
private:
    uint64_t topic_id;
    std::string topic_name;

    std::list<std::shared_ptr<Subscriber>> subscriber_list;
    std::unordered_map<uint64_t, std::list<std::shared_ptr<Subscriber>>::iterator> subscribers;

    mutable std::mutex mtx;

public:
    Topic(const uint64_t topic_id, std::string topic_name)
        : topic_id(topic_id)
        , topic_name(std::move(topic_name))
    {}

    uint64_t get_topic_id() const { return topic_id; }
    const std::string& get_topic_name() const { return topic_name; }

    // O(1) addition
    bool add_subscriber(const std::shared_ptr<Subscriber>& subscriber) {
        if (subscriber == nullptr) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mtx);

        const uint64_t id = subscriber->get_subscriber_id();
        if (subscribers.find(id) != subscribers.end()) {
            std::cout << "Subscriber with id: [" << id << "] already exists\n";
            return false;
        }

        subscriber_list.push_back(subscriber);
        try {
            subscribers.emplace(id, std::prev(subscriber_list.end()));
        }
        catch (...) {
            subscriber_list.pop_back();
            throw;
        }
        return true;
    }

    // O(1) removal
    bool remove_subscriber(const std::shared_ptr<Subscriber>& subscriber) {
        if (subscriber == nullptr) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mtx);

        const uint64_t id = subscriber->get_subscriber_id();
        auto it = subscribers.find(id);
        if (it == subscribers.end()) {
            std::cout << "Subscriber with id: [" << id << "] doesn't exists\n";
            return false;
        }

        subscriber_list.erase(it->second);
        subscribers.erase(it);
        return true;
    }

    void publish(const Message& message) const {
        std::vector<std::shared_ptr<Subscriber>> subscribers_snapshot;
        {
            std::lock_guard<std::mutex> lock(mtx);
            subscribers_snapshot.assign(subscriber_list.begin(), subscriber_list.end());
        }

        for (const auto& subscriber : subscribers_snapshot) {
            subscriber->on_message(message);
        }
    }
};

class PubSubSystem {
private:
    std::unordered_map<uint64_t, std::shared_ptr<Topic>> topics;

    mutable std::mutex mtx;

public:
    std::shared_ptr<Topic> create_topic(const uint64_t topic_id, const std::string& name) {
        std::lock_guard<std::mutex> lock(mtx);

        auto [it, inserted] = topics.try_emplace(topic_id, std::make_shared<Topic>(topic_id, name));
        return it->second;
    }

    bool subscribe(const uint64_t topic_id, const std::shared_ptr<Subscriber>& subscriber) {
        std::shared_ptr<Topic> current_topic;
        {
            std::lock_guard<std::mutex> lock(mtx);

            auto it = topics.find(topic_id);
            if (it == topics.end()) {
                return false;
            }
            
            current_topic = it->second;
        }

        return current_topic->add_subscriber(subscriber);
    }

    bool unsubscribe(const uint64_t topic_id, const std::shared_ptr<Subscriber>& subscriber) {
        std::shared_ptr<Topic> current_topic;
        {
            std::lock_guard<std::mutex> lock(mtx);

            auto it = topics.find(topic_id);
            if (it == topics.end()) {
                return false;
            }
            
            current_topic = it->second;
        }

        return current_topic->remove_subscriber(subscriber);
    }

    void publish(const uint64_t topic_id, const Message& message) const {
        std::shared_ptr<Topic> current_topic;
        {
            std::lock_guard<std::mutex> lock(mtx);

            auto it = topics.find(topic_id);
            if (it == topics.end()) {
                return;
            }
            
            current_topic = it->second;
        }

        current_topic->publish(message);
    }
};

class Publisher {
private:
    uint64_t publisher_id;
    PubSubSystem& system;

public:
    Publisher(const uint64_t publisher_id, PubSubSystem& system)
        : publisher_id(publisher_id)
        , system(system)
    {}

    void publish(const uint64_t topic_id, const Message& message) const {
        system.publish(topic_id, message);
    }
};

int main()
{
    std::shared_ptr<Subscriber> sub1 = std::make_shared<PrintSubscriber>(1, "Mansimar Anand 1");
    std::shared_ptr<Subscriber> sub2 = std::make_shared<PrintSubscriber>(2, "Mansimar Anand 2");
    std::shared_ptr<Subscriber> sub3 = std::make_shared<PrintSubscriber>(3, "Mansimar Anand 3");
    std::shared_ptr<Subscriber> sub4 = std::make_shared<PrintSubscriber>(4, "Mansimar Anand 4");
    std::shared_ptr<Subscriber> sub5 = std::make_shared<PrintSubscriber>(5, "Mansimar Anand 5");
    std::shared_ptr<Subscriber> sub6 = std::make_shared<PrintSubscriber>(6, "Mansimar Anand 6");

    PubSubSystem pub_sub;
    pub_sub.create_topic(1, "Topic 1");
    pub_sub.create_topic(2, "Topic 2");

    pub_sub.subscribe(1, sub1);
    pub_sub.subscribe(1, sub2);
    pub_sub.subscribe(1, sub3);
    pub_sub.subscribe(1, sub4);

    pub_sub.subscribe(2, sub3);
    pub_sub.subscribe(2, sub4);
    pub_sub.subscribe(2, sub5);
    pub_sub.subscribe(2, sub6);

    std::unique_ptr<Publisher> news_publisher = std::make_unique<Publisher>(1, pub_sub);
    news_publisher->publish(1, Message("Today is christmas"));

    std::unique_ptr<Publisher> sports_publisher = std::make_unique<Publisher>(2, pub_sub);
    sports_publisher->publish(2, Message("Derby day"));

    pub_sub.unsubscribe(1, sub2);
    news_publisher->publish(1, Message("Evening bulletin"));
    news_publisher->publish(2, Message("Cross-posted score alert"));

    return 0;
}
