# How Cyan's safety effects system works

The interesting thing about Cyan's safety effects system is that it doesn't actually need a special language construct to represent safety contexts. It uses a fixed identifier as the common interface, and something C++ already has: **lexical scopes and unqualified name lookup**.

The entire mechanism revolves around deliberately declaring variables with the same name in different scopes. By shadowing an existing declaration, Cyan changes which safety state the compiler sees when it encounters a safety-related macro.

This is what makes it possible to implement `$unsafe`, `$safe`, and `$unreliable` without introducing a compiler plugin, modifying the language, or maintaining some external representation of the current safety context.

The identifier is not qualified with a namespace when it is referenced by the macro.

That is intentional.

Because the compiler performs ordinary unqualified name lookup, it will resolve the identifier to whichever declaration is visible in the current lexical scope.

Let's break it down.

## Establishing the default safety context

The first piece of the implementation is a globally visible object:

```cpp
inline constexpr ::cyan::detail::safety<true>
cyan_safety_object_private_and_secret_do_not_use;
```

The `safety` class in `::cyan::detail` is a class template parameterized by a boolean:

```cpp
template<bool safety_ = true>
class safety final
{
    // ...
};
```

By default, `safety` represents a safe context:

- `safety<true>` represents a safe context.
- `safety<false>` represents an unsafe context.

The object above is therefore a globally accessible representation of the default safe context.

The `$safety` macro simply queries that object:

```cpp
#define $safety static_cast<bool>(cyan_safety_object_private_and_secret_do_not_use)
```

And this is where shadowing comes in. Notice here what I mentioned about the unqualified name lookup.

Because `cyan_safety_object_private_and_secret_do_not_use` is unqualified, the unqualified name lookup will search for it in the inner-most scope. This allows the macros `$unsafe` and `$safe` to shadow such unqualified name, and replace it with a `safety<false>` and `safety<true>` type.

Let's see that in more detail.


## `$unsafe`: changing the context through shadowing

Consider the following code:

```cpp
void example()
{
    $unsafe
    {
        static_assert(not $safety);
    }

    static_assert($safety);
}
```

How does this work?

The `$unsafe` macro expands into something conceptually equivalent to:

```cpp
if constexpr(
    static constexpr ::cyan::detail::safety<false>
    cyan_safety_object_private_and_secret_do_not_use; true
)
{
    static_assert(not $safety);
}
```

It declares a new object with exactly the same name as the global object.

However, this declaration exists in the innermost lexical scope.

As a result, it **shadows the global declaration**.

When `$safety` is expanded inside the block, unqualified name lookup finds the local `safety<false>` object instead of the global `safety<true>` object.

Consequently:

```cpp
static_assert(not $safety); // true
```

Once the block ends, the local declaration disappears from the relevant lookup scope. The global declaration becomes visible again:

```cpp
static_assert($safety); // true
```

There is no variable being modified, no global state being toggled, and no runtime mechanism responsible for restoring the previous context.

C++ already handles all of that through its ordinary scope and name-lookup rules.

That's the fundamental trick.

## `$safe`: restoring safety through another layer of shadowing

The `$safe` macro uses exactly the same principle, except that it introduces a `safety<true>` declaration.

Conceptually, its expansion looks like this:

```cpp
if constexpr(
    static constexpr ::cyan::detail::safety<true>
    cyan_safety_object_private_and_secret_do_not_use; true
)
    if constexpr(
        static constexpr ct_loc // a type with the current location metadata
        cyan_location_object_private_and_secret_do_not_use; true
    )
{
    // Safe context
}
```

There are two important declarations here.

The first shadows the current safety object:

```cpp
static constexpr ::cyan::detail::safety<true>
cyan_safety_object_private_and_secret_do_not_use;
```

This does the same of what we discussed with `$unsafe`, but it sets the type of the name as `safety<true>` instead.

The second introduces a location object:

```cpp
static constexpr ::cyan::detail::ct_loc
cyan_location_object_private_and_secret_do_not_use;
```

This records where the explicit safe context was established.

This allows Cyan to distinguish between an implicitly safe context and a context explicitly established with `$safe`, which is useful when generating diagnostics.

For example:

```cpp
void example()
{
    $unsafe
    {
        static_assert(not $safety);

        $safe
        {
            static_assert($safety);
        }

        static_assert(not $safety);
    }
}
```

The sequence is straightforward:

1. `$unsafe` introduces `safety<false>`, shadowing the global `safety<true>`.
2. `$safe` introduces another declaration, this time `safety<true>`, shadowing the previous `safety<false>`.
3. Exiting `$safe` restores visibility of the enclosing `safety<false>`.
4. Exiting `$unsafe` restores visibility of the global `safety<true>`.

In other words, **safety contexts behave like a stack thanks to the compiler's lexical scope rules.**

## `$unreliable`: using function parameters as safety contexts

The same technique also works across function boundaries.

Consider:

```cpp
void dangerous_operation $unreliable()
{
    static_assert(not $safety);
}
```

The `$unreliable` macro expands into a parameter declaration.

Conceptually:

```
void dangerous_operation(
    const ::cyan::detail::safety<false>
    cyan_safety_object_private_and_secret_do_not_use
)
{
    static_assert(not $safety);
}
```

Function parameters are visible throughout the function body. Therefore, the additional parameter shadows the globally defined safe-context object.

The function body consequently behaves as an unsafe context.

Unlike `$unsafe`, which introduces a declaration within a block, `$unreliable` uses the function's parameter scope to achieve exactly the same effect.

This is also why `$unreliable` works with ordinary function declarations and definitions: it isn't a special function attribute. It's a macro that modifies the function's actual parameter list.

The implementation provides `$unreliable_self` for explicit-object-parameter member functions as well.


## Enforcing unsafe calls

So far, we've seen how Cyan determines whether the current context is safe or unsafe.

But how does it actually enforce the requirement that unreliable functions must only be called from unsafe contexts?

This is where the `$()` macro and the `safety::check` function come into play.

Consider:

```cpp
void read_value();

void read_value $unreliable();
```

These are two different overloads.

The second declaration receives an additional parameter of type `safety<false>` through macro expansion.

Now consider:

```cpp
void example()
{
    read_value();

    $unsafe
    {
        read_value $();
    }
}
```

The ordinary call:

```cpp
read_value();
```

selects the safe overload.

The explicit call:

```cpp
read_value $();
```

expands into something conceptually equivalent to:

```cpp
read_value(
    cyan_safety_object_private_and_secret_do_not_use.check()
);
```

The result of `check()` is a `safety<false>` object, which supplies the additional argument required by the unreliable overload.

The actual implementation inside the `safety` class is approximately:

```cpp
consteval safety<false> check() noexcept
{
    static_assert(not safety_, "call to an unreliable function requires an unsafe block");

    return safety<false>{};
}
```

The key is the `safety_`, safety's template boolean.

When the compiler resolves `check()` against a `safety<true>` object, the condition is true, and the static assertion rejects the operation.

When it resolves `check()` against a `safety<false>` object, the condition is false, and the assertion is discarded.

The function returns the marker object, allowing overload resolution to proceed.

This produces the two-way safety mechanism:

| Current context | Ordinary call `f()` | Explicit call `f $()` |
| --------------- | ------------------- | --------------------- |
| Safe            | Safe overload       | Compilation error     |
| Unsafe          | Safe overload       | Unreliable overload   |

This distinction is important.

Entering an unsafe context does not automatically make ordinary function calls unreliable. The programmer must explicitly request the unreliable overload at the call site with the `$()`.

Likewise, an unreliable function cannot be called through the explicit unsafe syntax without first having an unsafe context.

The mechanism therefore enforces two separate decisions:

1. The declaration identifies an operation that requires an unsafe context.
2. The call site explicitly acknowledges that requirement.

And both decisions are enforced at compile time.


## Why the location tracking exists

As I already mentioned, `$safe` introduces another shadowed identifier:

```cpp
cyan_location_object_private_and_secret_do_not_use
```

This is not necessary to determine whether a context is implicitly (with the global identifier) safe or explicitly safe. This improves the compile-time diagnostics.

Cyan uses `ct_loc` to represent source locations as compile-time information:

```cpp
template<
    ct_str file_,
    std::size_t line_,
    std::size_t column_,
    ct_str function_,
>
struct ct_loc final
{
    // ...
};
```

The global location object represents the absence of an explicitly declared safe block.

When `$safe` introduces its own location object, it shadows that global object in exactly the same way as the safety object.

The `$()` macro then supplies both the current safe-context location and the current call-site location to `check()` as template arguments.

This allows Cyan to produce diagnostics that identify not only where an unreliable call occurred, but also which explicit `$safe` region prevented it.