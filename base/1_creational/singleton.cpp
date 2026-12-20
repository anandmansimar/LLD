#include <iostream>

class Singleton {
private:
    inline static std::unique_ptr<Singleton> ob;

    Singleton() = default;

public:
    // delete copy
    Singleton(const Singleton&) = delete;
    bool operator=(const Singleton&) = delete;

    // delete move
    Singleton(const Singleton&&) = delete;
    bool operator==(const Singleton&&) = delete;

    static Singleton* get_instance() {
        if (ob == nullptr) {
            ob.reset(new Singleton());
        }

        return ob.get();
    }
};

int main()
{
    auto ob = Singleton::get_instance();
    std::cout << ob << std::endl;

    return 0;
}
