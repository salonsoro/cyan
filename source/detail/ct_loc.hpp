#if cyan_version_major >= 0 && cyan_version_minor >= 1 && cyan_version_patch >= 0
#ifndef cyan_header_guard_detail_ct_loc
#define cyan_header_guard_detail_ct_loc

#include "detail/ct_str.hpp"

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

#endif
#endif