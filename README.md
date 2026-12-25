# LLD

Pointers to always remember
- Reserve capacities for in-build data structures like std::unordered_map | std::undered_set | std::set | std::map.
- Always make virtual destructor to default for abstract classes.
- Use smart pointers.
- Return smart pointers and objects with references.
- Use rule of 3 and rule of 5.

Rules to use locking
    What I'm protecting:
        - Simple shared state -> mutex
        - Read-heavy shares state -> shared_mutex

    How do I need to hold the lock
        - Scope end -> lock_guard
        - Shared read access -> shared_lock
        - Multiple mutex simultaneously -> scoped_lock
        - Unlock manually -> unique_lock

    
