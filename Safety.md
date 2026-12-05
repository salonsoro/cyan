# Cyan Safety: A Practical Guide

## Motivation

C++ is used in a remarkably broad range of domains, each with its own requirements, constraints, and definition of what constitutes safe software.

MISRA has its own set of requirements. The video game industry has another. High-frequency trading has different priorities still. NASA, Google, and countless other organizations have their own engineering standards and safety requirements.

And rightly so. What is acceptable in one domain may be entirely unacceptable in another. A universal set of safety rules would either be too restrictive for some applications or too permissive for others.

This is why we need something different: not another set of guidelines, but a general-purpose mechanism for expressing and enforcing them.

Cyan's safety system is designed around this idea. Rather than prescribing what every project must consider safe or unsafe, it provides the means for each project to define its own safety requirements and have them enforced at compile time.

The objective is simple: **let projects define their own rules; let the compiler enforce them.**

But how do we achieve this without imposing a particular safety philosophy on C++ or restricting existing code? The answer is to make safety an explicit part of the programming model, rather than a collection of rules imposed from the outside.

Cyan's safety system is an opt-in, compile-time mechanism for making potentially unsafe operations explicit in C++ APIs and at their call sites. It lets a library distinguish ordinary operations from operations that require the caller to accept responsibility for a precondition or invariant.

> **The key idea:** an operation declared `$unreliable` requires an explicit unsafe call form with `$` and derivates. A call to it from a safe context is rejected unless it is placed inside an explicit `$unsafe` region. This is known as the two-way unsafe mechanism.

## Why this matters in C++

C++ gives programmers direct control over memory, object lifetimes, arithmetic, resource management, and machine-level operations. That control is a major strength: it enables systems programming, predictable performance, and abstractions with very little overhead.

The same control means that many correctness conditions are conventions rather than properties checked by the language. Examples include but are not limited to:

- An integer addition must not overflow when using a signed integer type.
- An array index must identify an element that actually exists.
- A pointer must be non-null, point to a live object, and be correctly aligned before it is dereferenced.
- An object must be initialized before its value is read.
- A sorting comparator must satisfy the algorithm's ordering requirements.

When these conditions are violated, the result can be undefined behavior (UB), a wrong result, or a program failure. Undefined behavior is especially problematic because the compiler is allowed to optimize under the assumption that the program does not execute it. A bug can therefore appear far away from the original mistake, or behave differently after an apparently unrelated optimization or compiler change.

Cyan addresses one part of this problem: it gives APIs a way to say, in the type-level calling interface, **“this operation is not part of the ordinary safe interface; calling it requires an explicit acknowledgement.”** The programmer still has to establish the required conditions, but the code makes the point where that responsibility is accepted much easier to find.

## The safety model

Cyan maintains a compile-time safety context. The context can be queried with `$safety` and changed locally with `$unsafe` and `$safe`.

- Ordinary code is implicitly safe.
- A function declared with `$unreliable` is an unreliable operation. Its body is compiled in an implicitly unsafe context.
- `$unsafe` explicitly enters an unsafe region.
- `$safe` explicitly establishes a safe region, including when nested inside an unsafe region.
- `$safety` evaluates to `true` in a safe context and `false` in an unsafe context.

These are compile-time markers. They do not add a runtime bounds check, pointer check, exception, or branch to the operation being marked.

### Declaring an unreliable function

Append `$unreliable` to a function declaration to mark it as requiring an unsafe call:

```cpp
void access_unchecked $unreliable(int index)
{
    // The implementation is in an implicitly unsafe context.
}
```

This annotation is suitable for operations whose correctness depends on a condition that the function itself does not establish. For example, an unchecked array accessor may require the caller to guarantee that the index is valid.

A function can also expose both a normal interface and an unreliable overload:

```cpp
void read_value();

void read_value $unreliable();
```

The ordinary spelling calls the ordinary overload. The unreliable overload is selected with the explicit checked call form:

```cpp
void use_value()
{
    read_value();

    $unsafe
    {
        read_value $();
    }
}
```

The explicit `$()` is important. Merely being inside an unsafe region does not change an ordinary `read_value()` call into a call to the unreliable overload. The caller must opt into that overload at the call site. That is the principle of the two-way unsafe mechanism.

This is because safe overloads of the functions you call must be visible and callable from within unsafe contexts, otherwise an unsafe context would cease to be a superset of a safe context, unnecessarily limiting what the programmer can do simply because they have opted into accepting additional responsibility.

### The two-way unsafe mechanism

Use `$()` to make an unreliable function call:

```cpp
void operation $unreliable();

void safe_caller()
{
    // operation $(); // Rejected: this safe context has not accepted the unsafe call.

    $unsafe
    {
        operation $(); // Explicitly accepted.
    }
}
```

The compile-time check rejects the unsafe call when it appears in an implicitly safe context or in a region explicitly marked `$safe`. The diagnostic identifies the call site and, where available, the safe region that established the restriction.

An unreliable function can call another unreliable function directly through `$()` because its body is already an unsafe context:

```cpp
void low_level_step $unreliable();

void low_level_sequence $unreliable()
{
    low_level_step $();
}
```

This makes the unsafe dependency visible in the implementation as well as in callers.

### Explicitly marking regions

`$unsafe` marks the following statement or compound statement as unsafe:

```cpp
void inspect(int* pointer)
{
    $unsafe
    {
        // Operations here are in an unsafe context.
    }
}
```

`$safe` can establish a safe region inside an unsafe one:

```cpp
void inspect(int* pointer)
{
    $unsafe
    {
        // Unsafe operations may be performed here.

        $safe
        {
            // Unreliable calls are not permitted here without leaving
            // this safe region and entering an explicit unsafe region.
        }

        // Unsafe operations may be performed here.
    }
}
```

This is useful when a function has a small low-level section but most of its work should remain subject to the safe-call rule. It also lets a function intentionally re-establish a safe boundary instead of allowing an unsafe context to spread through an entire block.

### Checking the current context

`$safety` can be used in compile-time conditions and assertions:

```cpp
static_assert($safety);

void ordinary_function()
{
    static_assert($safety);
}

void unreliable_function $unreliable()
{
    static_assert(not $safety);
}

void explicitly_unsafe()
{
    $unsafe
    {
        static_assert(not $safety);
    }
}
```

```cpp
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

void safety_aware_class()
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
}
```

This is primarily useful to generic code and to test or document the context in which a declaration is being compiled.

## Related call forms

The implementation provides related forms for contexts where an ordinary function-call expression is not the right syntax:

| Form | Intended use |
|---|---|
| `$()` | Call an unreliable function or callable object. |
| `$list(...)` | Select/check an unreliable construction or list-initialization path. |
| `$subscript(...)` | Select/check an unreliable `operator[]` path. |
| `$_(...)` | Function-less checked form for `requires` expressions and constant-evaluation block contexts. |
| `$_list(...)` | Function-less checked list-initialization form. |
| `$_subscript(...)` | Function-less checked subscript form. |

For example, the implementation's array wrapper provides a checked accessor and an unchecked accessor:

```cpp
template<int count>
struct array
{
    int elements[count];

    std::optional<const int&> operator[](int index) const
    {
        if (index >= 0 && index < count)
            return elements[index];
        return std::nullopt;
    }

    const int& operator[] $unreliable(int index) const
    {
        return elements[index];
    }
};
```

A caller can use the checked interface with normal subscript syntax, or use `$subscript` when it has independently established the precondition for the unreliable overload:

```cpp
array<3> values{{10, 20, 30}};
int index = 1;

// Checked result: the caller must handle the optional.
auto result = values[index];

// Unchecked result: the caller is responsible for proving the index valid.
$unsafe
{
    const int& value = values $subscript(index);
}
```

The function-less forms (`$_(...)`, `$_list(...)`, `$_subscript(...)`) are useful in consteval blocks and compound constraints contexts where the function signature is lacking.

## Member functions and callable objects

The implementation also provides `$unreliable_self` for member functions that use C++'s explicit object parameter mechanism. This lets a callable member operation, including `operator()`, participate in the same checked-call model.

The tests demonstrate an unreliable call operator being invoked through `$()`:

```cpp
struct callable
{
    consteval bool operator() $unreliable_self()
    {
        return true;
    }
};

void test_callable()
{
    constexpr callable object;

    $unsafe
    {
        static_assert(object $());
    }
}
```

Use the member form only where the explicit-object-parameter requirements of the implementation are met. It is not a general annotation for every ordinary member-function declaration.

## An important lambda pitfall

A lambda does not automatically inherit an unsafe callable interface just because it is defined inside an unsafe region.

Consider this pattern:

```cpp
void dangerous_operation $unreliable();

void example()
{
    $unsafe
    {
        auto callback = []
        {
            dangerous_operation $();
        };

        $safe
        {
            callback(); // The lambda itself has an ordinary call operator.
        }
    }
}
```

The unsafe call inside the lambda is checked where the lambda body is compiled. However, the closure's `operator()` is not automatically marked unreliable. As a result, the lambda can be invoked later from a safe context through its ordinary call operator.

When the callback itself must only be invoked from an unsafe context, declare the lambda with `$unreliable`:

```cpp
void dangerous_operation $unreliable();

void example()
{
    $unsafe
    {
        auto callback = [] $unreliable()
        {
            dangerous_operation $();
        };

        // Invoke it using the checked call form from an unsafe context.
        callback $();
    }
}
```

**Rule of thumb:** annotate the callable boundary, not just the unsafe operation inside the callable. This applies to lambdas and to callbacks passed through function references or other callable interfaces.

## Practical examples

The following examples illustrate the kinds of contracts Cyan can make explicit. They are patterns, not automatic checks performed by the library on arbitrary C++ code.

### 1. Initialization and potentially uninitialized state

A type can provide a normal constructor that initializes all members and an unreliable constructor that deliberately leaves a member uninitialized:

```cpp
class int_wrapper
{
    bool initialized;
    int value;

public:
    int_wrapper() : initialized(true), value(0) {}

    int_wrapper $unreliable() : initialized(false) {}

    std::optional<int> get() const
    {
        if (initialized)
            return value;
        return std::nullopt;
    }

    int get $unreliable() const
    {
        return value;
    }
};
```

The normal interface represents the state honestly: callers get a value only when the object has one. The unreliable constructor and accessor expose the lower-level option, but require the caller to acknowledge that the member may not have been initialized.

This prevents users from reading an uninitialized `int` in a safe context. The operation that may do so is gated under an explicit unsafe context.

### 2. Signed integer overflow

Signed integer overflow is undefined behavior in C++. A safe addition API can prevent it, for example by using saturating arithmetic:

```cpp
int add(int a, int b)
{
    constexpr int min = std::numeric_limits<int>::min();
    constexpr int max = std::numeric_limits<int>::max();

    if (b > 0 && a > max - b)
        return max;

    if (b < 0 && a < min - b)
        return min;

    return a + b;
}

int add $unreliable(int a, int b)
{
    return a + b;
}
```

The safe overload defines behavior at the limits. The unreliable overload performs ordinary signed addition and relies on the caller to establish that the sum is representable.

If a caller has proved that both operands are non-negative and no greater than half the maximum value, it can make that proof visible at the call site:

```cpp
constexpr int max = std::numeric_limits<int>::max();

if (a >= 0 && b >= 0 && a <= max / 2 && b <= max / 2)
{
    $unsafe
    {
        return add $(a, b);
    }
}

return add(a, b);
```

The important distinction is between a general call, which uses the safe behavior, and a call made under a locally established precondition, which explicitly opts into the unreliable implementation. In the supplied test snippet, the expression `add(a, b)` inside `$unsafe` still selects the ordinary overload; use `add $(a, b)` to select the unreliable overload.

### 3. Floating-point sorting and NaN

A comparison using ordinary floating-point `<` does not provide a strict weak ordering when NaN values are present: comparisons involving NaN are false, which can break the ordering assumptions required by sorting algorithms.

A safe sorting interface can use an ordering operation that provides a total ordering for floating-point values, while an unreliable overload can use ordinary `std::sort` with its default comparison:

```cpp
void sort_decimals(std::vector<float>& values)
{
    std::sort(values.begin(), values.end(),
        [](float a, float b)
        {
            return std::is_lt(std::strong_order(a, b));
        });
}

void sort_decimals $unreliable(std::vector<float>& values)
{
    std::sort(values.begin(), values.end());
}
```

A dispatching function can inspect the input and select the appropriate interface. When the input contains NaN, it must either use an ordering that handles NaN or explicitly accept the precondition of the unchecked version. The unsafe call makes that decision visible rather than hiding it inside an ordinary `sort_decimals(values)` call.

### 4. Bounds-checked and unchecked access

An API can return an optional reference for checked access and provide an unreliable overload for callers that have already established the index is valid:

```cpp
template<int size_>
requires(size_ > 0)
struct array
{
    int array_[size_];

    std::optional<const int&> operator[](const int index) const
    {
        if(index >= 0 and index < size_)
            return array_[index];
        return std::nullopt;
    }

    const int& operator[] $unreliable(const int index) const
    {
        return array_[index];
    }
};
```

This gives callers two clear choices: handle the possibility of an invalid index, or establish the precondition and use the unchecked path explicitly.

### 5. Raw pointer dereferencing

A raw pointer wrapper can expose a checked dereference that returns an optional reference and an unreliable dereference that assumes the pointer is valid:

```cpp
class raw_ptr
{
    int* m_ptr = nullptr;
public:
    raw_ptr& operator=(int* const pointer)
    {
        m_ptr = pointer;
        return *this;
    }

    std::optional<int&> operator*()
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
```

The checked version handles a null pointer. The unreliable version is appropriate only when the caller can establish the stronger preconditions.

A non-null check alone does not prove that a pointer is valid: the pointer must also refer to a live object, with the appropriate type, alignment, and access permissions. Cyan does not infer or verify those lifetime properties for a raw pointer.

### 6. Inheritance and polymorphism

Cyan's safety mechanism works with ordinary C++ inheritance and virtual dispatch. An unreliable pure virtual function can be declared in a base class and overridden by derived classes, preserving the unsafe calling interface requirement throughout the inheritance hierarchy.

Consider an abstract byte source that provides both a bounds-checked interface and an unchecked implementation:

```cpp
struct byte_source
{
    virtual ~byte_source() noexcept = default;

    virtual std::size_t size() const noexcept = 0;

    virtual std::byte read $unreliable(std::size_t index) const noexcept = 0;

    bool read(std::size_t index, std::byte& output) const noexcept
    {
        if(index >= size())
            return false;

        $unsafe
        {
            output = this->read $(index);
        }

        return true;
    }
};
```

A derived class can implement the unreliable virtual operation without having to duplicate the safety checks:

```cpp
struct memory_source final : byte_source
{
    using byte_source::read;

    std::byte bytes[3]{std::byte(10u), std::byte(20u), std::byte(30u)};

    std::size_t size() const noexcept override
    {
        return 3uz;
    }

    // Without $unreliable, the function signature wouldn't match the one given by byte_source
    std::byte read $unreliable(std::size_t index) const noexcept override
    {
        return bytes[index];
    }
};
```

The base class provides the safe interface, while the derived class supplies the actual low-level implementation. The safe interface validates the index before entering an explicit `$unsafe` region and invoking the unreliable virtual function.

This allows callers to use polymorphic objects without having to accept unsafe operations themselves:

```cpp
void inspect(const byte_source& source)
{
    std::byte value{};

    // Safe polymorphic call.
    if(source.read(1uz, value))
    {
        // Use the value.
    }
}
```

Alternatively, a caller that has independently established the required precondition can explicitly invoke the unreliable virtual operation:

```cpp
void inspect_unchecked(const byte_source& source)
{
    $unsafe
    {
        const std::byte value = source.read $(1uz);
    }
}
```

### 7. Foreign-function interfaces and shared-library boundaries

Cyan's safety mechanism also works across separately compiled translation units and shared-library boundaries. A function exposed with C language linkage can be marked `$unreliable`, allowing a C++ consumer to retain Cyan's compile-time safety checks when calling into an external library.

Consider a library exposing an unreliable function:

**Public header (`api.hpp`):**

```cpp
extern "C" int cyan_external_read $unreliable(
    const int* value
);
```

**Library implementation (`library.cpp`):**

```cpp
#include "api.hpp"

extern "C" int cyan_external_read $unreliable(
    const int* value
)
{
    static_assert(not $safety);

    return *value;
}
```

The library can be compiled independently into a shared library. Its consumer only needs the public declaration:

**Executable (`main.cpp`):**

```cpp
#include "api.hpp"

int main() noexcept
{
    const int value = 42;
    int result = 0;

    $unsafe
    {
        result = cyan_external_read $(&value);
    }

    return result == value ? 0 : 1;
}
```

The consumer can invoke the unreliable function using the ordinary Cyan calling convention, even though its implementation resides in a separately compiled binary.

The important point is that the safety contract is preserved across the library boundary: `$unreliable` establishes the required callable interface, while `$()` supplies the compile-time safety marker and verifies that the caller has explicitly entered an unsafe context.

This does **not** introduce a runtime safety check or require the library implementation to be visible to the consumer. The declaration is sufficient.

Thus, Cyan does not need to be confined to header-only code or a single executable. Its safety annotations can participate in separately compiled libraries and C-linkage interfaces without abandoning the ordinary Cyan calling convention.

## Why Cyan is compatible with existing C++

Cyan is designed for incremental adoption. It does not redefine the C++ language, or change the behavior of built-in expressions. The different organizations can establish their safety protocols and enforce these at compile-time.

### Existing code remains ordinary C++

Code that does not use Cyan's annotations and call forms continues to use ordinary C++ declarations and expressions. There is no requirement to convert an entire project before using the system. A team can start by marking a small number of APIs whose preconditions are easy to violate, then expand the annotated surface over time. As with any macro-based DSL, the header makes its macro names visible to the preprocessor; projects that already use the same `$` spellings need to account for possible macro collisions.

### The safe interface remains the default

Where a normal overload and an unreliable overload are both provided, ordinary syntax selects the normal overload:

```cpp
foo();       // Normal overload.

foo $();     // Explicit unreliable overload; requires an unsafe context.
```

Even inside `$unsafe`, writing `foo()` still calls the normal overload. The unsafe context does not silently change every ordinary call in the block into an unchecked call.

### It complements rather than replaces C++

Cyan does not require users to abandon raw pointers, custom allocators, templates, standard containers, or low-level optimizations. It lets library authors distinguish operations that establish their own safety conditions from operations that depend on the caller to establish them.

## How this helps during day-to-day development

The benefit is not limited to preventing a single invalid call. The annotations create a more useful workflow around assumptions and code review.

1. **Make preconditions visible in the API.** A reviewer can identify an unchecked accessor, raw dereference, or operation with a caller-provided invariant by looking for `$unreliable`.
2. **Make the acknowledgement visible at the call site.** A search for `$()` and related forms highlights places where code deliberately crosses the unsafe boundary.
3. **Keep the unsafe region small.** A caller can validate input in ordinary code, enter `$unsafe` only around the operation that uses the established invariant, and return to `$safe` when appropriate.
4. **Preserve a straightforward default path.** Most callers can use a checked overload and avoid reasoning about the low-level precondition themselves.
5. **Improve diagnostics.** A rejected call can report its source location and the safe region that requires the unsafe operation to be moved behind an explicit boundary.
6. **Adopt incrementally.** Existing APIs can remain unchanged while new or especially risky APIs gain checked and unreliable variants.

For example, rather than asking every caller to remember that `array[index]` is unchecked, a library can make the checked form natural and the unchecked form explicit. Reviewers then spend less time rediscovering hidden assumptions and more time verifying the relatively small number of places that intentionally accept them.

### Built-in types and standard-library types are unchanged

Cyan does not modify the language's fundamental types or standard-library types. `int`, pointers, arrays, `std::vector`, `std::optional`, and other standard types retain their ordinary C++ semantics.

For example, Cyan does not automatically bounds-check `vector[index]`, prevent signed overflow in normal int's `a + b`, or validate a raw pointer before `*pointer`. Those guarantees must come from the API you call, a wrapper you provide, or checks you write yourself.

The examples use wrappers and overloads to demonstrate how a project can offer a checked interface alongside an unreliable one. They do not mean the underlying C++ types have become safe.

### Unary and binary operator expressions are not generally intercepted

Cyan does not automatically route ordinary unary and binary operator expressions through an unreliable-call check. Expressions such as `a + b`, `*pointer`, `left == right`, or `a * b` retain their normal C++ behavior unless the operation is expressed through an API that uses Cyan's checked calling forms.

The implementation provides a dedicated `$subscript(...)` form for an unreliable `operator[]`, but that should not be confused with general instrumentation of all overloaded or built-in operators.

If an operation needs an explicit safety boundary, expose it through a named function or another supported annotated interface rather than assuming ordinary operator syntax will be intercepted.

### `$unreliable` changes the callable signature

The implementation represents the safety context in the function's parameter interface using an additional marker parameter. This enables compile-time checking and overload selection, but it means `$unreliable` is not an ABI-neutral annotation.

Applying it to an externally visible method or function can change its function type, mangled symbol, and binary calling interface. Existing binaries and separately compiled callers may no longer be compatible. Treat this as an API/ABI change: coordinate it with consumers and rebuild the relevant components.

### Compiler and diagnostic support varies

The implementation uses C++26 facilities, including compile-time strings and location metadata, and uses `__cpp_static_assert` to select richer compile-time diagnostic messages when the compiler supports the required static-assert message form. On compilers without that support, the diagnostic falls back to a more generic message.

## Recommended adoption strategy

Cyan is most useful when introduced around APIs with clear, explainable preconditions. A practical adoption sequence is:

1. Identify operations whose correctness currently depends on caller discipline: unchecked indexing, raw pointer dereferencing, uninitialized storage, arithmetic with a representability precondition, or algorithms with input-specific requirements.
2. Provide a checked or safer default interface where practical.
3. Mark the lower-level alternative `$unreliable` and document its precondition in ordinary API documentation.
4. Use `$()` or the corresponding supported form only after the caller has established that precondition.
5. Keep `$unsafe` blocks as narrow as possible, and use `$safe` to re-establish a safe context around code that should not make unreliable calls.
6. Review every unreliable call as a point where the program accepts responsibility for a condition that Cyan does not prove.

The result is still C++, with C++'s flexibility and performance model. The difference is that important safety assumptions become part of the API design and are visible in normal code review, instead of living only in comments, developer memory, or undocumented conventions.