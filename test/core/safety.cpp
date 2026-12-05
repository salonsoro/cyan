// Copyright (c) 2026 Samuel Alonso Rodríguez. All rights reserved.
#include "core/safety.hpp"

#if defined(__GNUC__) && !defined(__clang__)
_Pragma("GCC diagnostic push")
_Pragma("GCC diagnostic ignored \"-Wshadow\"") // this showcases what needs to be done in GCC
#endif                                         // fortunately this is only needed with $unreliable_self and $unreliable
                                               // hopefully GCC solves this soon
void test_gcc_shadowing $unreliable()
{
    #if defined(__GNUC__) && !defined(__clang__)
    _Pragma("GCC diagnostic pop")
    #endif
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wshadow"
#endif


// basic usages

static_assert($safety, "we're in the implicitly safe context");

void test_implicit_safe()
{
    static_assert($safety, "we're in the implicitly safe context");
}

void test_implicit_unsafe $unreliable()
{
    static_assert(not $safety, "we're in the implicitly unsafe context, because of $unreliable");
}

void test_explicit_unsafe_context()
{
    $unsafe static_assert(not $safety, "we're in the explicitly unsafe context");
}

void test_explicit_unsafe_context_block()
{
    $unsafe
    {
        static_assert(not $safety, "we're in the explicitly unsafe context");
    }
}

void test_explicit_safe_context()
{
    $unsafe $safe static_assert($safety, "we're in the explicitly safe context");
}

void test_explicit_safe_context_block()
{
    $unsafe
    {
        $safe
        {
            static_assert($safety, "we're in the explicitly safe context");
        }
    }
}

void test_propagated_unsafe $unreliable() {}

void test_propagation_unsafe $unreliable()
{
    test_propagated_unsafe $();
}

void foo() {}

void foo $unreliable() {}

void test_dispatch_foo()
{
    foo(); // this calls the normal foo

    $unsafe foo $(); // this calls the unsafe foo
}

void test_dispatch_foo_two_way_showcase()
{
    foo(); // this calls the normal foo

    $unsafe
    {
        foo(); // this calls the normal foo, even when we're in the unsafe context

        foo $(); // this is the two-way unsafe call
                 // you need both an $unsafe and $ (or derivate forms) to call the unsafe foo
    }
}

void test_dispatch_foo_error_implicit_safe_showcase()
{
    foo(); // this calls the normal foo

    $unsafe foo $(); // this calls the unsafe foo

    /**
     * uncomment the following foo call to see the following error:
     *
     * 'test/core/safety.cpp:98:5' @ 'void test_dispatch_foo_error_implicit_safe_showcase()' error:
	 * call to an unreliable function from the implicitly safe context requires an unsafe block
     */
    
    // foo $();
}

void test_dispatch_foo_error_explicit_safe_showcase()
{
    foo(); // this calls the normal foo

    $unsafe foo $(); // this calls the unsafe foo

    /**
     * uncomment the following foo call to see the following error:
     *
     * 'test/core/safety.cpp:117:15' @ 'void test_dispatch_foo_error_explicit_safe_showcase()' error:
	 * call to an unreliable function from the safe context declared in 'test/core/safety.cpp:115:5' @
     * 'void test_dispatch_foo_error_explicit_safe_showcase()' requires an unsafe block
     */
    
    $safe
    {
        // foo $();
    }
}

template<class Fn, class... Args>
concept unsafe_callable = requires $unreliable(Fn&& fn, Args&&... args)
{
    static_cast<Fn&&>(fn) $_(static_cast<Args&&>(args)...);
};

void unreliable_fn $unreliable(int) {}

void test_unsafe_callable()
{
    static_assert(unsafe_callable<decltype(unreliable_fn), int>);
}

template<class Self, class... Args>
concept unsafe_access = requires $unreliable(Self&& self, Args&&... args)
{
    static_cast<Self&&>(self) $_subscript(static_cast<Args&&>(args)...);
};

struct unreliable_access
{
    void operator[] $unreliable(int){}
};

void test_unsafe_access()
{
    static_assert(unsafe_access<unreliable_access, int>);
}

class unreliable_construct
{
    bool m_result;
public:
    constexpr unreliable_construct() : m_result(false){}

    constexpr unreliable_construct $unreliable() : m_result(true){}

    constexpr bool result()
    {
        return m_result;
    }
};

consteval bool test_unreliable_construct()
{
    $unsafe
    {
        unreliable_construct my_var $list();
        return my_var.result();
    }
}

void bar $unreliable() {}

void test_unreliable_delegate(void (&delegate) $unreliable())
{
    $unsafe delegate $();
}

consteval bool test_unsafe_lambda()
{
    constexpr auto lambda = [] $unreliable() consteval
    {
        return $safety;
    };

    // you can't do the following
    // return lambda();

    $unsafe return lambda $();
}

struct qux
{
    consteval bool operator() $unreliable_self()
    {
        return true;
    }

    consteval bool member_function $unreliable_self(const& self)
    {
        return self $();
    }
};

void test_unreliable_self()
{
    constexpr qux my_qux;

    $unsafe static_assert(my_qux $());
    $unsafe static_assert(my_qux.member_function $());
}

// potential pitfalls

void a_very_unsafe_function $unreliable() {}

void test_lambda_pitfall()
{
    $unsafe
    {
        // this is not how you do it!
        // you must declare the lambda with $unreliable to make 'unsafe_lambda' only callable from unsafe contexts!!!
        auto unsafe_lambda = []
        {
            a_very_unsafe_function $();
        };

        $safe
        {
            unsafe_lambda(); // this is calling the 'a_very_unsafe_function' from within a safe context
        }
    }
}

// a few real-world cases where this system can help

#include <cmath>
#include <limits>
#include <random>
#include <vector>
#include <version>
#include <cstdlib>
#include <compare>
#if __cpp_lib_saturation_arithmetic >= 202603L
#include <numeric>
#endif
#include <optional>
#include <algorithm>

class int_wrapper
{
    bool m_initialized;

    int m_value;
public:
    // zero-init
    int_wrapper() : m_initialized(true), m_value(0){}

    // m_value remains uninitialized
    int_wrapper $unreliable() : m_initialized(false){}

    std::optional<int> value() const
    {
        if(m_initialized)
            return m_value;
        return std::nullopt;
    }

    int value $unreliable() const
    {
        return m_value;
    }
};

bool test_initialization()
{
    int_wrapper safe_wrapper; // zero-init

    $unsafe if(safe_wrapper.value $() not_eq 0)
        std::abort();

    $unsafe
    {
        int_wrapper unsafe_wrapper $list();
        
        if(unsafe_wrapper.value().has_value())
            std::abort();

        return true;
    }
}

int add(const int a, const int b)
{
    #if __cpp_lib_saturation_arithmetic >= 202603L

    return std::saturating_add(a, b);

    #else

    constexpr int min = std::numeric_limits<int>::min();
    constexpr int max = std::numeric_limits<int>::max();

    if(b > 0 and a > max - b)
        return max;

    if(b < 0 and a < min - b)
        return min;

    return a + b;

    #endif
}

int add $unreliable(const int a, const int b)
{
    return a + b; // signed overflow is ub
}

int random_int()
{
    thread_local std::mt19937 engine{std::random_device{}()};

    std::uniform_int_distribution<int> distribution{0, std::numeric_limits<int>::max()};

    return distribution(engine);
}

bool test_add()
{
    constexpr int half = std::numeric_limits<int>::max() / 2;

    const int a = random_int(), b = random_int();

    if(a <= half and b <= half)
    {
        // i know 'a' and 'b' will not be bigger than the maximum value for 'int'

        $unsafe add(a, b);
    }
    else
    {
        add(a, b);
    }

    return true;
}

void sort_decimals(std::vector<float>& numbers)
{
    std::ranges::sort(numbers, [](const float a, const float b)
    {
        return std::is_lt(std::strong_order(a, b));
    });
}

void sort_decimals $unreliable(std::vector<float>& numbers)
{
    std::ranges::sort(numbers);
}

bool has_nan(const std::vector<float>& numbers)
{
    for(const float number : numbers)
        if(std::isnan(number))
            return true;
    return false;
}

void sort_dispatch(std::vector<float>& numbers)
{
    if(has_nan(numbers))
    {
        $unsafe sort_decimals $(numbers);
    }
    else
        sort_decimals(numbers);
}

bool test_sort()
{
    constexpr float pi = 3.2f;

    std::vector<float> my_decimals {pi, 67.f, 0.f};
    
    sort_dispatch(my_decimals);

    constexpr float nan = std::numeric_limits<float>::quiet_NaN();

    std::vector<float> my_decimals2 { 0.f, 67.f, pi, nan};

    sort_dispatch(my_decimals2);

    return std::ranges::is_sorted(my_decimals);
}

template<int size_>
requires(size_ > 0)
struct array
{
    int array_[static_cast<unsigned>(size_)];

    std::optional<const int> operator[](const int index) const
    {
        if(index >= 0 and index < size_)
            return array_[index];
        return std::nullopt;
    }

    const int& operator[] $unreliable(const int index) const
    {
        return array_[index];
    }

    consteval int size()
    {
        return size_;
    }
};

bool test_oob()
{
    array<3> my_arr{{0, 67, 100}};
    
    // i do not know whether idx is bigger than the size of my array

    const int idx = random_int();

    const std::optional<const int> my_opt = my_arr[idx];

    if(my_opt.has_value())
    {
        // access my_opt's int
    }

    if(idx < my_arr.size())
        $unsafe
        {
            // i know it is safe to access 'my_arr' with 'idx'
            [[maybe_unused]] const int& my_value = my_arr $subscript(idx);

            $safe
            {
                // do things with my_value
            }
        }
    
    return true;
}

class raw_ptr
{
    int* m_ptr = nullptr;
public:
    raw_ptr& operator=(int* const pointer)
    {
        m_ptr = pointer;
        return *this;
    }

    std::optional<int> operator*()
    {
        if(m_ptr == nullptr)
            return std::nullopt;

        return *m_ptr;
    }

    int& dereference $unreliable()
    {
        return *m_ptr;
    }
};

bool test_raw_ptr()
{
    raw_ptr my_ptr;

    int my_value = random_int();
    my_ptr = &my_value;

    // here i know my_ptr has the address of 'my_value' and 'my_value' has a valid lifetime

    $unsafe
    {
        int& my_value2 = my_ptr.dereference $();

        if(my_value2 not_eq my_value)
            return $safety;
    }

    my_ptr = nullptr;

    constexpr int half = std::numeric_limits<int>::max() / 2;

    if(my_value < half)
        my_ptr = &my_value;

    // here i do not know if 'my_ptr' is 'nullptr' or points to 'my_value'

    std::optional<int> my_opt = *my_ptr;

    if(my_opt.has_value())
    {
        // access my_opt's int
    }

    return true;
}

template<bool safe>
struct safety_aware
{
    // remote unsafe method
    // only discoverable if safe_struct was constructed with safe = false
    void unsafe_procedure $unreliable()
    requires(not safe)
    {}

    // remote safe method
    // only discoverable if safe_struct was constructed with safe = true
    void safe_procedure()
    requires safe
    {}
};

bool test_safety_aware_class()
{
    safety_aware<$safety> safe;

    // error: unsafe_procedure's constraints are not satisfied and hence it's unusable
    // $unsafe safe.unsafe_procedure $();

    // good
    safe.safe_procedure();

    $unsafe
    {
        safety_aware<$safety> unsafe;
        // error: safe_procedure's constraints are not satisfied and hence it's unusable
        // unsafe.safe_procedure();

        // good
        unsafe.unsafe_procedure $();
    }

    return $safety;
}

struct polymorphic_source
{
    virtual ~polymorphic_source() noexcept = default;

    virtual std::size_t size() const = 0;

    virtual std::byte read $unreliable(std::size_t index) const = 0;

    auto read(std::size_t index, std::byte& output) const -> bool
    {
        static_assert($safety);

        if(index >= size())
            return false;

        // the index has been validated above
        $unsafe
        {
            static_assert(not $safety);

            output = this->read $(index);
        }

        return true;
    }
};

struct forward_byte_source final : polymorphic_source
{
    // prevent the derived overload from hiding the inherited safe overload
    using polymorphic_source::read;

    std::byte bytes_[3]{std::byte(0x10u), std::byte(0x20u), std::byte(0x30u)};

    [[nodiscard]] auto size() const -> std::size_t override
    {
        return sizeof(bytes_);
    }
    
    auto read $unreliable(std::size_t index) const -> std::byte override
    {
        static_assert(not $safety);

        return bytes_[index];
    }
};

struct reverse_byte_source final : polymorphic_source
{
    using polymorphic_source::read;

    std::byte bytes_[3]{std::byte(0x10u), std::byte(0x20u), std::byte(0x30u)};

    [[nodiscard]] auto size() const -> std::size_t override
    {
        return sizeof(bytes_);
    }

    [[nodiscard]] auto read $unreliable(std::size_t index) const -> std::byte override
    {
        static_assert(not $safety);

        return bytes_[2uz - index];
    }
};

bool test_polymorphism()
{
    const forward_byte_source forward;
    const reverse_byte_source reverse;

    const polymorphic_source* sources[2]{&forward, &reverse};

    constexpr std::byte expected[2][3]{
        {std::byte(0x10u), std::byte(0x20u), std::byte(0x30u)},
        {std::byte(0x30u), std::byte(0x20u), std::byte(0x10u)}
    };

    for(std::size_t source = 0uz; source < 2uz; ++source)
    {
        for(std::size_t index = 0uz; index < 3uz; ++index)
        {
            std::byte value{};

            if(not sources[source]->read(index, value))
                return false;

            if(value != expected[source][index])
                return false;
        }

        // Out-of-bounds access must be rejected by the safe interface.
        std::byte ignored{};

        if(sources[source]->read(3uz, ignored))
            return false;
    }

    return true;
}

bool test_polymorphism_unsafe()
{
    const forward_byte_source forward;
    const reverse_byte_source reverse;

    const polymorphic_source* sources[2]{&forward, &reverse};

    constexpr std::byte expected[2][3]{
        {std::byte(0x10u), std::byte(0x20u), std::byte(0x30u)},
        {std::byte(0x30u), std::byte(0x20u), std::byte(0x10u)}
    };

    for(std::size_t source = 0uz; source < 2uz; ++source)
    {
        for(std::size_t index = 0uz; index < 3uz; ++index)
        {
            $unsafe
            {
                // Explicitly selects the unreliable virtual overload.
                if(sources[source]->read $(index) not_eq expected[source][index])
                    return false;

                // Still selects the ordinary safe overload.
                // Being inside $unsafe does not change overload selection.
                std::byte value{};

                if(not sources[source]->read(index, value))
                    return false;

                if(value != expected[source][index])
                    return false;
            }
        }
    }

    return true;
}

[[nodiscard]] auto cyan_test() noexcept -> bool
{
    $unsafe test_gcc_shadowing $();

    $unsafe test_propagation_unsafe $();
    test_dispatch_foo();
    test_dispatch_foo_two_way_showcase();
    test_dispatch_foo_error_implicit_safe_showcase();
    test_dispatch_foo_error_explicit_safe_showcase();

    static_assert(test_unreliable_construct());

    test_unreliable_delegate(bar);

    test_lambda_pitfall();

    return $safety and
    test_initialization() and
    test_add() and
    test_sort() and
    test_oob() and
    test_raw_ptr() and
    test_safety_aware_class() and
    test_polymorphism() and
    test_polymorphism_unsafe();
}

int main()
{
    return not cyan_test();
}