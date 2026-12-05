// Copyright (c) 2026 Samuel Alonso Rodríguez. All rights reserved.
#ifndef cyan_header_guard_core_safety
#define cyan_header_guard_core_safety

#include <source_location>
#include "detail/ct_loc.hpp"

namespace cyan::detail
{
    template<bool safety_ = true>
    class [[nodiscard]] safety final
    {
        explicit consteval safety() noexcept = default;
    public:
        constexpr ~safety() noexcept = default;

        consteval safety(const safety& other) noexcept = default;

        consteval safety(safety&& other) noexcept = default;

        safety& operator=(const safety&) = delete;

        safety& operator=(safety&&) = delete;

        [[nodiscard]] explicit consteval operator bool() const noexcept
        {
            return safety_;
        }

        template<ct_str pwd>
        [[nodiscard]] static consteval auto do_not_use() noexcept -> safety
        {
            static_assert(
                pwd == "0123456789abcdefghijklmnopqrstuvwxyz",
                "please do not manually construct this type"
            );
            return safety{};
        }
        
        template<ct_loc block, ct_loc current>
        [[nodiscard]] static consteval auto check() noexcept -> safety<false>
        {
            if constexpr(safety_)
            {
                #if __cpp_static_assert >= 202306L
                if constexpr(current.within_requires())
                {
                    if constexpr(block.global())
                        static_assert(false,
                            ct_str{"\n"} +
                            current.location() +
                            " error:\n\t"
                            "call to an unreliable function from the implicitly safe context "
                            "requires an unsafe block"
                        );
                    else
                        static_assert(false,
                            ct_str{"\n"} +
                            current.location() +
                            " error:\n\t"
                            "call to an unreliable function from the safe context declared in " +
                            block.location_with_function() +
                            " requires an unsafe block"
                        );
                }
                else if constexpr(block.global())
                    static_assert(false,
                        ct_str{"\n"} +
                        current.location_with_function() +
                        " error:\n\t"
                        "call to an unreliable function from the implicitly safe context requires "
                        "an unsafe block"
                    );
                else
                    static_assert(false,
                        ct_str{"\n"} +
                        current.location_with_function() +
                        " error:\n\t"
                        "call to an unreliable function from the safe context declared in " +
                        block.location_with_function() +
                        " requires an unsafe block"
                    );
                #else
                static_assert(false,
                    "\nerror:\n\t"
                    "call to an unreliable function requires an unsafe block"
                );
                #endif
            }
            return safety<false>{};
        }
    };
}

inline constexpr ::cyan::detail::safety
cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<>::do_not_use<
    ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"}
>();

#include "detail/dollar_ext.hpp"

#define $safety static_cast<bool>(cyan_safety_object_private_and_secret_do_not_use)

#ifdef __clang__

#define $unreliable(...) \
( \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wshadow\"") \
    [[maybe_unused]] const ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use \
    _Pragma("clang diagnostic pop") \
    __VA_OPT__(,) __VA_ARGS__ \
)

#elifdef _MSC_VER

#define $unreliable(...) \
( \
    __pragma(warning(push)) \
    __pragma(warning(disable : 4456)) \
    __pragma(warning(disable : 4459)) \
    [[maybe_unused]] const ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use \
    __pragma(warning(pop)) \
    __VA_OPT__(,) __VA_ARGS__ \
)

#else

#define $unreliable(...) \
( \
    [[maybe_unused]] const ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use \
    __VA_OPT__(,) __VA_ARGS__ \
)

#endif

#ifdef __clang__

#define $unreliable_self(self, ...) \
( \
    this auto self, \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wshadow\"") \
    [[maybe_unused]] const ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use \
    _Pragma("clang diagnostic pop") \
    __VA_OPT__(,) __VA_ARGS__ \
)

#elifdef _MSC_VER

#define $unreliable_self(self, ...) \
( \
    this auto self, \
    __pragma(warning(push)) \
    __pragma(warning(disable : 4456)) \
    __pragma(warning(disable : 4459)) \
    [[maybe_unused]] const ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use \
    __pragma(warning(pop)) \
    __VA_OPT__(,) __VA_ARGS__ \
)

#else

#define $unreliable_self(self, ...) \
( \
    this auto self, \
    [[maybe_unused]] const ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use \
    __VA_OPT__(,) __VA_ARGS__ \
)

#endif

// function-less $list for requires and consteval contexts
#define $_list(...) \
{ \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column() \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
}

// function-less $subscript for requires and consteval contexts
#define $_subscript(...) \
[ \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column() \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
]

// function-less $ for requires and consteval contexts
#define $_(...) \
( \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column() \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
)

#ifdef _MSC_VER

#define $list(...) \
{ \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__FUNCSIG__} \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
}

#else

#define $list(...) \
{ \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__PRETTY_FUNCTION__} \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
}

#endif

#ifdef _MSC_VER

#define $subscript(...) \
[ \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__FUNCSIG__} \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
]

#else

#define $subscript(...) \
[ \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__PRETTY_FUNCTION__} \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
]

#endif

#ifdef _MSC_VER

#define $(...) \
( \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__FUNCSIG__} \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
)

#else

#define $(...) \
( \
    cyan_safety_object_private_and_secret_do_not_use.template check< \
        cyan_location_object_private_and_secret_do_not_use, \
        ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__PRETTY_FUNCTION__} \
        >{} \
    >() \
    __VA_OPT__(,) __VA_ARGS__ \
)

#endif

#ifdef __clang__

#define $unsafe \
_Pragma("clang diagnostic push") \
_Pragma("clang diagnostic ignored \"-Wshadow\"") \
if constexpr( \
    [[maybe_unused]] static constexpr ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<false>::do_not_use< \
        ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"} \
    >(); true \
) \
_Pragma("clang diagnostic pop")

#elifdef _MSC_VER

#define $unsafe \
__pragma(warning(push)) \
__pragma(warning(disable : 4456)) \
__pragma(warning(disable : 4459)) \
if constexpr( \
    [[maybe_unused]] static constexpr ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<false>::do_not_use< \
        ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"} \
    >(); true \
) \
__pragma(warning(pop))

#else

#define $unsafe \
_Pragma("GCC diagnostic push") \
_Pragma("GCC diagnostic ignored \"-Wshadow\"") \
if constexpr( \
    [[maybe_unused]] static constexpr ::cyan::detail::safety<false> \
    cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<false>::do_not_use< \
        ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"} \
    >(); true \
) \
_Pragma("GCC diagnostic pop")

#endif

#ifdef __clang__

#define $safe \
_Pragma("clang diagnostic push") \
_Pragma("clang diagnostic ignored \"-Wshadow\"") \
if constexpr( \
    [[maybe_unused]] static constexpr ::cyan::detail::safety \
    cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<>::do_not_use< \
        ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"} \
    >(); true \
) \
    if constexpr( \
        [[maybe_unused]] static constexpr ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__PRETTY_FUNCTION__} \
        > \
        cyan_location_object_private_and_secret_do_not_use; true \
    ) \
_Pragma("clang diagnostic pop")

#elifdef _MSC_VER

#define $safe \
__pragma(warning(push)) \
__pragma(warning(disable : 4456)) \
__pragma(warning(disable : 4459)) \
if constexpr( \
    [[maybe_unused]] static constexpr ::cyan::detail::safety \
    cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<>::do_not_use< \
        ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"} \
    >(); true \
) \
    if constexpr( \
        [[maybe_unused]] static constexpr ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__FUNCSIG__} \
        > \
        cyan_location_object_private_and_secret_do_not_use; true \
    ) \
__pragma(warning(pop))

#else

#define $safe \
_Pragma("GCC diagnostic push") \
_Pragma("GCC diagnostic ignored \"-Wshadow\"") \
if constexpr( \
    [[maybe_unused]] static constexpr ::cyan::detail::safety \
    cyan_safety_object_private_and_secret_do_not_use = ::cyan::detail::safety<>::do_not_use< \
        ::cyan::detail::ct_str{"0123456789abcdefghijklmnopqrstuvwxyz"} \
    >(); true \
) \
    if constexpr( \
        [[maybe_unused]] static constexpr ::cyan::detail::ct_loc< \
            ::cyan::detail::ct_str{__FILE__}, \
            __LINE__, \
            ::std::source_location::current().column(), \
            ::cyan::detail::ct_str{__PRETTY_FUNCTION__} \
        > \
        cyan_location_object_private_and_secret_do_not_use; true \
    ) \
_Pragma("GCC diagnostic pop")

#endif

#endif