#if cyan_version_major >= 0 && cyan_version_minor >= 1 && cyan_version_patch >= 0
#ifndef cyan_header_guard_detail_ct_str
#define cyan_header_guard_detail_ct_str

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

#endif
#endif