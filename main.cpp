#include <print>
#include <string>
#include <vector>
#include <functional>
#include <optional>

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

    struct functor_t {
        template<typename Fn, typename F>
        constexpr auto operator() (Fn&& fn, F&& fa) const {
            return tag_invoke(*this, std::forward<Fn>(fn), std::forward<F>(fa));
        }
    };

    inline constexpr functor_t fmap{};

    template<typename Fn, typename F>
    concept Functor = requires(Fn&& fn, F a) {
        { caskell::fmap(std::forward<Fn>(fn), a) } -> std::same_as<F>;
    };

    template<typename Fn, typename T>
    auto tag_invoke(functor_t, Fn&& fn, std::optional<T> fa) -> std::optional<std::invoke_result_t<Fn, T>> {
        if(fa) return { std::invoke(std::forward<Fn>(fn), *fa) };
        return std::nullopt;
    }

    template<typename Fn, typename T>
    auto tag_invoke(functor_t, Fn&& fn, std::vector<T> fa) -> std::vector<std::invoke_result_t<Fn, T>> {
        for(auto& x : fa) x = std::invoke(std::forward<Fn>(fn), x);
        return fa;
    }

    /*
        Applicative

        class Functor f => Applicative (f :: * -> *) where
            pure :: a -> f a
            (<*>) :: f (a -> b) -> f a -> f b
            GHC.Base.liftA2 :: (a -> b -> c) -> f a -> f b -> f c
            (*>) :: f a -> f b -> f b
            (<*) :: f a -> f b -> f a
    */

    struct pure_t {
        template<typename F, typename... Args>
        constexpr auto operator() (F&& f, Args&&... a) const {
            return tag_invoke(*this, std::forward<F>(f), std::forward<Args>(a)...);
        }
    };
    inline constexpr pure_t pure{};
    
    template<typename Container, typename... Args>
    inline auto tag_invoke(pure_t, const Container&, Args&&... as) {
        return Container{ std::forward<Args>(as)...};
    }

    template<typename T>
    inline auto tag_invoke(pure_t, const std::optional<T>&) -> std::optional<T> { return std::nullopt; }

    template<typename T>
    inline auto tag_invoke(pure_t, const std::optional<T>&, T&& x) { return std::forward<T>(x); }

    struct applicative_t /* (<*>) */ {
        template<typename FFn, typename Fa>
        constexpr auto operator() (FFn&& ffn, Fa&& fa) const {
            return tag_invoke(*this, std::forward<FFn>(ffn), std::forward<Fa>(fa));
        }
    };

    // (<*>)
    inline constexpr applicative_t apply{};

    template<typename FFn, typename A>
    inline auto tag_invoke(applicative_t, std::optional<FFn>&& ffn, std::optional<A> fa) -> std::optional<std::invoke_result_t<FFn, A>> {
        if (ffn && fa) return { std::invoke(*ffn, *fa) };
        return std::nullopt;
    }

    template<typename FFn, typename A> // A = std::optional int // FFn = B(A)
    auto tag_invoke(applicative_t, std::vector<FFn>&& ffn, std::vector<A> fa) -> std::vector<std::invoke_result_t<FFn, A>> {
        std::vector<std::invoke_result_t<FFn, A>> result;
        result.reserve(ffn.size()*fa.size());
        for(auto const& f : ffn)
            for(auto const& x : fa)
                result.push_back(std::invoke(f, x));
        return result;
    }
} // namespace caskell

template<class T, class CharT>
struct std::formatter<std::optional<T>, CharT> {
    std::formatter<T, CharT> inner; // reuse T’s formatter

    constexpr auto parse(std::basic_format_parse_context<CharT>& ctx) {
        // forward any format spec to the inner formatter
        return inner.parse(ctx);
    }

    template<class FormatContext>
    auto format(const std::optional<T>& opt, FormatContext& fc) const {
        if (opt) return inner.format(*opt, fc);
        return std::format_to(fc.out(), "std::nullopt");
    }
};

int main (int argc, char const** argv) {
    using namespace std::string_literals;
    // [\x->(Just 3)] <*> [Just 10, Just 20]
    std::println("Applicative: {}", caskell::pure(std::vector<int>{}));
    std::println("Applicative: {}", caskell::pure(std::vector<int>{}, 1, 2, 3));
    std::println("Applicative: {}", caskell::pure(std::optional<int>{}));
    std::println("Applicative: {}", caskell::pure(std::optional<int>{}, 4));
    std::println("Applicative: {}", caskell::pure(std::optional<std::string>{}, "Hello"));
}