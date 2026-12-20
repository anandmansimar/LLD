#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <ctime>
#include <list>

enum class TaskStatusEnum : uint8_t {
    Selected,
    InProgress,
    InReview,
    Done
};

enum class TaskPriorityEnum : uint8_t {
    Low,
    Medium,
    High
};

enum class TaskComplexityEnum : uint8_t {
    Easy,
    Medium,
    Hard
};

uint64_t generate_random_id() {
    std::srand(std::time(0));
    return std::rand();
}

class User {
private:
    uint64_t user_id;
    std::string user_name;

public:
    User()
        : user_id(0)
        , user_name("Unknown")
    {}

    User(const uint64_t _id, const std::string& _name)
        : user_id(_id)
        , user_name(_name)
    {}

    uint64_t get_user_id() const {
        return user_id;
    }

    std::string get_user_name() const {
        return user_name;
    }
};

class Comment {
private:
    uint64_t comment_id;
    std::chrono::system_clock::time_point timestamp;
    std::string content;
    User* user = nullptr;

public:
    Comment(const uint64_t timestamp, User* const user, const std::string& content)
        : comment_id(generate_random_id())
        , timestamp(std::chrono::system_clock::now())
        , content(content)
        , user(user)
    {}
};

class StateContext {
public:
    TaskStatusEnum get_next_state(const TaskStatusEnum status) const {
        switch(status) {
            case TaskStatusEnum::Selected:
                return TaskStatusEnum::InProgress;
            case TaskStatusEnum::InProgress:
                return TaskStatusEnum::InReview;
            case TaskStatusEnum::InReview:
                return TaskStatusEnum::Done;
            case TaskStatusEnum::Done:
                return TaskStatusEnum::Done;
        }
    }
};

class Task {
private:
    uint64_t task_id;
    std::string task_name;
    std::string task_description;
    TaskStatusEnum task_status = TaskStatusEnum::Selected;
    TaskPriorityEnum task_priority = TaskPriorityEnum::Medium;
    TaskComplexityEnum task_complexity = TaskComplexityEnum::Medium;
    std::string deadline;
    std::vector<Comment> comments;
    std::vector<User*> watchers;

    User assignee;
    User reporter;

public:
    Task()
        : task_id(generate_random_id())
        , task_name("Unknown")
    {}

    Task(
        const std::string& task_name,
        const std::string& task_description,
        const TaskStatusEnum task_status,
        const TaskPriorityEnum task_priority,
        const TaskComplexityEnum task_complexity,
        const std::string& deadline
    )
        : task_id(generate_random_id())
        , task_name(task_name)
        , task_description(task_description)
        , task_status(task_status)
        , task_priority(task_priority)
        , task_complexity(task_complexity)
        , deadline(deadline)
    {}

    void set_task_name(const std::string& task_name) {
        this->task_name = task_name;
    }

    void set_task_description(const std::string& task_description) {
        this->task_description = task_description;
    }

    void set_assignee(const User& user) {
        this->assignee = user;
    }

    void set_reporter(const User& user) {
        this->reporter = user;
    }

    void set_state(const TaskStatusEnum status) {
        this->task_status = status;
    }

    void set_task_priority(const TaskPriorityEnum priority) {
        this->task_priority = priority;
    }

    void set_task_complexity(const TaskComplexityEnum complexity) {
        this->task_complexity = complexity;
    }

    void set_task_deadline(const std::string& deadline) {
        this->deadline = deadline;
    }
};

class TaskBuilder {
private:
    Task task_;

public:
    TaskBuilder() = default;

    TaskBuilder& task_name(const std::string& name) {
        task_.set_task_name(name);
        return *this;
    }

    TaskBuilder& task_description(const std::string& description) {
        task_.set_task_description(description);
        return *this;
    }

    TaskBuilder& assignee(const User& user) {
        task_.set_assignee(user);
        return *this;
    }

    TaskBuilder& reporter(const User& user) {
        task_.set_reporter(user);
        return *this;
    }

    TaskBuilder& status(TaskStatusEnum status) {
        task_.set_state(status);
        return *this;
    }

    TaskBuilder& priority(TaskPriorityEnum priority) {
        task_.set_task_priority(priority);
        return *this;
    }

    TaskBuilder& complexity(TaskComplexityEnum complexity) {
        task_.set_task_complexity(complexity);
        return *this;
    }

    TaskBuilder& deadline(const std::string& deadline) {
        task_.set_task_deadline(deadline);
        return *this;
    }

    Task build() const {
        return task_;
    }
};

class TaskSortStrategy {
public:
    virtual std::vector<Task*> sort(std::vector<Task*>&) = 0;
};

class TaskSortByPriority : public TaskSortStrategy {
public:
    std::vector<Task*> sort(std::vector<Task*>&) override {}
};

class TaskSortByCreation : public TaskSortStrategy {
public:
    std::vector<Task*> sort(std::vector<Task*>&) override {}
};

class TaskManagerInterface {
private:
    std::vector<uint64_t> task_list;
    std::unordered_map<uint64_t, Task*> task_mapping;

    TaskSortStrategy* task_sort_strategy = nullptr;

public:
    Task* get_task() {}
    Task* create_task() {
        Task task = TaskBuilder()
            .task_name("Implement order matching")
            .task_description("Implement price-time priority matching")
            .priority(TaskPriorityEnum::High)
            .complexity(TaskComplexityEnum::Hard)
            .status(TaskStatusEnum::Selected)
            .deadline("2026-10-20")
            .build();
    }

    void set_task_sort_strategy(TaskSortStrategy* const strategy) {
        this->task_sort_strategy = strategy;
    }

    std::vector<Task*> get_task_list() {
        return task_sort_strategy->sort(task_list);
    }
};

class TaskManagerSystem {
private:
    TaskManagerInterface task_manager;
    std::unordered_map<uint64_t, User*> user_mapping;
};

int main()
{

}
