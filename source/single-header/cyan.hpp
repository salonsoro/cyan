// Copyright (c) 2026 Samuel Alonso Rodríguez. All rights reserved.
#ifndef cyan_header_guard_cyan_cyan
#define cyan_header_guard_cyan_cyan

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdollar-in-identifier-extension"
#endif

#include <cstddef>

namespace cyan::detail
{
    // constant template string
    template<std::size_t size_>
    requires(size_ > 0uz)
    struct [[nodiscard]] ct_str final
    {
        char content[size_];

        constexpr ~ct_str() noexcept = default;

        explicit consteval ct_str() noexcept = default;

        consteval ct_str(const ct_str& other) noexcept = default;

        consteval ct_str(ct_str&& other) noexcept = default;

        ct_str& operator=(const ct_str&) = delete;

        ct_str& operator=(ct_str&&) = delete;

        explicit consteval ct_str(const char (&content_)[size_]) noexcept
        {
            for(std::size_t id = 0uz; id < size_; ++id)
                content[id] = content_[id];
        }

        // compare
        [[nodiscard]] consteval auto operator==(const ct_str& rhs) const noexcept -> bool
        {
            for(std::size_t id = 0uz; id < size_; ++id)
                if(content[id] not_eq rhs.content[id])
                    return false;
            return true;
        }

        template<std::size_t rhs_size>
        [[nodiscard]] consteval auto operator==(const ct_str<rhs_size>& rhs) const noexcept -> bool
        {
            if(size_ not_eq rhs_size)
                return false;
            for(std::size_t id = 0uz; id < size_; ++id)
                if(content[id] not_eq rhs.content[id])
                    return false;
            return true;
        }

        template<std::size_t rhs_size>
        [[nodiscard]] consteval auto operator==(const char (&rhs)[rhs_size]) const noexcept -> bool
        {
            if(size_ not_eq rhs_size)
                return false;
            for(std::size_t id = 0uz; id < size_; ++id)
                if(content[id] not_eq rhs[id])
                    return false;
            return true;
        }

        // append
        [[nodiscard]] consteval auto operator+(const ct_str& rhs) const noexcept
        {
            static constexpr std::size_t size_minus_one = size_ - 1uz;

            ct_str<size_ * 2uz - 1uz> result; // skip the null-terminator of the lhs

            std::size_t id = 0uz;
            for(; id < size_minus_one; ++id)
                result.content[id] = content[id];

            for(std::size_t id_rhs = 0uz; id_rhs < size_; ++id, ++id_rhs)
                result.content[id] = rhs.content[id_rhs];

            return result;
        }

        template<std::size_t rhs_size>
        [[nodiscard]] consteval auto operator+(const ct_str<rhs_size>& rhs) const noexcept
        {
            static constexpr std::size_t size_minus_one = size_ - 1uz;

            ct_str<size_ + rhs_size - 1uz> result;

            std::size_t id = 0uz;
            for(; id < size_minus_one; ++id)
                result.content[id] = content[id];

            for(std::size_t id_rhs = 0uz; id_rhs < rhs_size; ++id, ++id_rhs)
                result.content[id] = rhs.content[id_rhs];

            return result;
        }

        [[nodiscard]] consteval auto operator+(const char rhs) const noexcept
        {
            static constexpr std::size_t size_minus_one = size_ - 1uz;

            ct_str<size_ + 1uz> result;
            result.content[size_] = '\0';
            result.content[size_minus_one] = rhs;

            for(std::size_t id = 0uz; id < size_minus_one; ++id)
                result.content[id] = content[id];

            return result;
        }

        template<std::size_t rhs_size>
        [[nodiscard]] consteval auto operator+(const char (&rhs)[rhs_size]) const noexcept
        {
            static constexpr std::size_t size_minus_one = size_ - 1uz;

            ct_str<size_ + rhs_size - 1uz> result;

            std::size_t id = 0uz;
            for(; id < size_minus_one; ++id)
                result.content[id] = content[id];

            for(std::size_t id_rhs = 0uz; id_rhs < rhs_size; ++id, ++id_rhs)
                result.content[id] = rhs[id_rhs];

            return result;
        }

        [[nodiscard]] consteval auto data() const noexcept -> const char(&)[size_]
        {
            return content;
        }

        [[nodiscard]] static consteval auto size() noexcept -> std::size_t
        {
            return size_ - 1uz; // skip the null-terminator at the diagnostics
        }

        [[nodiscard]] consteval auto reverse() const noexcept -> ct_str
        {
            static constexpr std::size_t size_minus_one = size_ - 1uz,
                                         size_minus_two = size_ - 2uz;

            ct_str result;
            result.content[size_minus_one] = '\0';

            for(std::size_t id = 0uz; id < size_minus_one; ++id)
                result.content[id] = content[size_minus_two - id];
            
            return result;
        }
    };

    template<std::size_t natural>
    [[nodiscard]] static consteval auto natural_transform_size() noexcept -> std::size_t
    {
        std::size_t result = 1uz, number = natural;
        while(number >= 10uz)
        {
            number /= 10uz;
            ++result;
        }
        return result + 1uz;
    }

    template<std::size_t natural>
    [[nodiscard]] consteval auto natural_transform() noexcept
    {
        ct_str<natural_transform_size<natural>()> result;
        result.content[result.size()] = '\0';
        
        if(natural == 0uz)
            result.content[0uz] = '0';
        else
        {
            std::size_t number = natural, id = 0uz;
            while(number not_eq 0uz)
            {
                const std::size_t digit = number % 10uz;
                number /= 10uz;
                result.content[id++] = static_cast<char>('0' + digit);
            }
        }

        return result.reverse();
    }
}

namespace cyan::detail
{
    // compile-time location (unfortunately, std::source_location isn't suitable for this)
    template<
        ct_str file_ = ct_str{""},
        std::size_t line_ = 0uz,
        std::size_t column_ = 0uz,
        ct_str function_ = ct_str{""}
    >
    struct [[nodiscard]] ct_loc final
    {
        constexpr ~ct_loc() noexcept = default;

        explicit consteval ct_loc() noexcept = default;

        consteval ct_loc(const ct_loc& other) noexcept = default;

        consteval ct_loc(ct_loc&& other) noexcept = default;

        ct_loc& operator=(const ct_loc&) = delete;

        ct_loc& operator=(ct_loc&&) = delete;

        [[nodiscard]] static consteval auto global() noexcept -> bool
        {
            return file_ == ct_str{""};
        }

        [[nodiscard]] static consteval auto within_requires() noexcept -> bool
        {
            return function_ == ct_str{""};
        }

        [[nodiscard]] static consteval auto location() noexcept
        {
            return
                ct_str{"'"} +
                file_ +
                ':' +
                natural_transform<line_>() +
                ':' +
                natural_transform<column_>() +
                '\''
            ;
        }

        [[nodiscard]] static consteval auto location_with_function() noexcept
        {
            return
                ct_str{"'"} +
                file_ +
                ':' +
                natural_transform<line_>() +
                ':' +
                natural_transform<column_>() +
                "' @ '" +
                function_ +
                '\''
            ;
        }
    };
}

inline constexpr ::cyan::detail::ct_loc cyan_location_object_private_and_secret_do_not_use;

#include <source_location>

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