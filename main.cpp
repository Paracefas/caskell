#include <print>
#include <string>
#include <vector>
#include <functional>

namespace caskell {
    template<typename Tag, typename... Args>
    auto tag_invoke(Tag tag, Args&&... args) -> decltype(tag_invoke(tag, std::forward(args)...));

    struct semigroup_t {
        template<typename A>
        constexpr auto operator() (A const& lhs, A const& rhs) const {
            return tag_invoke(*this, lhs, rhs);
        }
    };
    // (<>)
    inline constexpr semigroup_t mappend{};

    
    template <typename T>
    concept Semigroup = requires(T a, T b) {
        { caskell::mappend(a, b) } -> std::same_as<T>;
    };
    
    inline std::string tag_invoke(semigroup_t, std::string const& lhs, std::string const& rhs) {
        return lhs + rhs;
    }
    
    template<typename T>
    std::vector<T> tag_invoke(semigroup_t, std::vector<T> const& lhs, std::vector<T> const& rhs) {
        std::vector<T> result;
        result.reserve(lhs.size() + rhs.size());
        result.insert(result.end(), lhs.begin(), lhs.end()); 
        result.insert(result.end(), rhs.begin(), rhs.end()); 
        return result;
    }

    struct monoid_t {
        template<typename T>
        constexpr auto operator() (T const& a) const {
            return tag_invoke(*this, a);
        }
    };

    inline constexpr monoid_t mempty{};

    template <typename T>
    concept Monoid = Semigroup<T> && requires {
        { caskell::mempty(std::declval<T>()) } -> std::same_as<T>;
    };

    inline std::string tag_invoke (monoid_t, std::string) { return ""; }
    template<typename T>
    inline std::vector<T> tag_invoke (monoid_t, std::vector<T>) { return {}; }
    inline int tag_invoke (monoid_t, int) { return 0; }
    inline double tag_invoke (monoid_t, double) { return 0.0; }

    template <Monoid T>
    T mconcat(const std::vector<T>& vec) {
        T result = mempty(T{});
        for (const auto& x : vec) {
            result = mappend(result, x);
        }
        return result;
    }
} // namespace caskell

int main (int argc, char const** argv) {
    using namespace std::string_literals;
    std::println("Semigroup: {}", caskell::mconcat(std::vector{ "Hello "s, "World!"s }));
    std::println("Semigroup: {}", caskell::mappend("Hello "s, "World!"s));
}