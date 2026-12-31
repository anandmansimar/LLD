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
#include <queue>
#include <thread>
#include <condition_variable>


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

    // for async programming
    std::queue<Message> message_queue;
    std::condition_variable cv;
    bool stopping = false;
    std::thread worker;

public:
    Topic(const uint64_t topic_id, std::string topic_name)
        : topic_id(topic_id)
        , topic_name(std::move(topic_name))
        , worker(&Topic::process_messages, this)
    {}

    ~Topic() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            stopping = true;
        }
        cv.notify_one();
        if (worker.joinable()) {
            worker.join();
        }
    }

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

    void publish(const Message& message) {
        {
            std::lock_guard<std::mutex> lock(mtx);

            if (stopping) {
                return;
            }
            
            message_queue.push(message);
        }

        cv.notify_one();
        return;
    }

    void process_messages() {
        while (true) {
            std::unique_lock<std::mutex> lock(mtx);

            cv.wait(lock, [this] {
                return stopping || !message_queue.empty();
            });
        
            if (stopping && message_queue.empty()) {
                return;
            }

            Message message = message_queue.front();
            message_queue.pop();

            std::vector<std::shared_ptr<Subscriber>> snapshot(
                subscriber_list.begin(), subscriber_list.end()
            );

            lock.unlock();

            for (const auto& subscriber : snapshot) {
                try {
                    subscriber->on_message(message);
                }
                catch (const std::exception& exception) {
                    std::cerr << "Subscriber error: " << exception.what() << std::endl;
                }
                catch (...) {
                    std::cerr << "Unknown subscriber error" << std::endl;
                }
            }
        }
        return;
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

int main() {
    PubSubSystem pub_sub;

    // 1. Topic creation (including idempotent duplicate creation)
    auto news_topic = pub_sub.create_topic(1, "News");
    auto sports_topic = pub_sub.create_topic(2, "Sports");
    auto duplicate_news = pub_sub.create_topic(1, "News Duplicate");
    std::cout << "[Setup] Topic 1 pointer matches duplicate create: "
              << (news_topic == duplicate_news ? "yes" : "no") << "\n";

    // 2. Subscribers
    std::vector<std::shared_ptr<Subscriber>> subs;
    for (uint64_t i = 1; i <= 6; ++i) {
        subs.push_back(std::make_shared<PrintSubscriber>(i, "Subscriber_" + std::to_string(i)));
    }

    // 3. Subscriptions + duplicate / missing-topic edge cases
    std::cout << "[Sub] Topic 1 add sub1: " << pub_sub.subscribe(1, subs[0]) << "\n";
    std::cout << "[Sub] Topic 1 add sub2: " << pub_sub.subscribe(1, subs[1]) << "\n";
    std::cout << "[Sub] Topic 1 add sub3: " << pub_sub.subscribe(1, subs[2]) << "\n";
    std::cout << "[Sub] Topic 1 add sub4: " << pub_sub.subscribe(1, subs[3]) << "\n";
    std::cout << "[Sub] Topic 1 duplicate sub2: " << pub_sub.subscribe(1, subs[1]) << "\n";
    std::cout << "[Sub] Missing topic 999: " << pub_sub.subscribe(999, subs[0]) << "\n";

    std::cout << "[Sub] Topic 2 add sub3..sub6: "
              << pub_sub.subscribe(2, subs[2]) << " "
              << pub_sub.subscribe(2, subs[3]) << " "
              << pub_sub.subscribe(2, subs[4]) << " "
              << pub_sub.subscribe(2, subs[5]) << "\n";

    // 4. Publishers (including cross-topic publishing and missing topic)
    Publisher news_publisher(1, pub_sub);
    Publisher sports_publisher(2, pub_sub);

    news_publisher.publish(1, Message("Christmas special edition"));
    sports_publisher.publish(2, Message("Derby kickoff"));
    news_publisher.publish(2, Message("Cross-posted derby injury update"));
    news_publisher.publish(404, Message("Dropped - topic does not exist"));

    // Allow workers to drain initial batch before mutating Topic 1 membership
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // 5. Unsubscribe (valid + idempotent repeat)
    std::cout << "[Unsub] Topic 1 remove sub2: " << pub_sub.unsubscribe(1, subs[1]) << "\n";
    std::cout << "[Unsub] Topic 1 remove sub2 again: " << pub_sub.unsubscribe(1, subs[1]) << "\n";

    // 6. Concurrent burst simulation across multiple publishers and a dynamic subscriber
    std::atomic<bool> start_flag{false};
    std::vector<std::thread> producers;

    producers.emplace_back([&] {
        while (!start_flag.load(std::memory_order_acquire)) {}
        for (int i = 0; i < 5; ++i) {
            news_publisher.publish(1, Message("News #" + std::to_string(i)));
        }
    });

    producers.emplace_back([&] {
        while (!start_flag.load(std::memory_order_acquire)) {}
        for (int i = 0; i < 5; ++i) {
            sports_publisher.publish(2, Message("Sports #" + std::to_string(i)));
        }
    });

    std::thread churn_thread([&] {
        while (!start_flag.load(std::memory_order_acquire)) {}
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        pub_sub.subscribe(1, subs[4]);   // sub5 joins Topic 1 mid-stream
        pub_sub.unsubscribe(2, subs[5]); // sub6 leaves Topic 2 mid-stream
    });

    start_flag.store(true, std::memory_order_release);
    for (auto& t : producers) {
        t.join();
    }
    churn_thread.join();

    // Wait for async Topic worker queues to flush before Topic destructors run
    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    // 7. Post-drain verification publish
    news_publisher.publish(1, Message("Final bulletin (sub2 absent, sub5 present)"));
    sports_publisher.publish(2, Message("Final score (sub6 absent)"));

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    return 0;
}
