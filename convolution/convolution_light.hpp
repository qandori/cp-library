#ifndef CONVOLUTION_LIGHT_HPP
#define CONVOLUTION_LIGHT_HPP

#include "../components/fps_light_ntt.hpp"
#include "convolution_fft.hpp"
#include "../components/convolution_mod_core.hpp"
#include "convolution_ring.hpp"
#include <complex>
#include <limits>
#include <type_traits>
#include <vector>

namespace light_convolution {
namespace detail {
template<class T> struct IsComplex : std::false_type {};
template<class T> struct IsComplex<std::complex<T>> : std::true_type {};
template<class T, class U>
std::vector<T> convert(const std::vector<U> &a) {
	std::vector<T> b;
	b.reserve(a.size());
	for (auto x : a) {
		if constexpr (std::is_integral_v<T>) b.push_back(x.val());
		else if constexpr (std::is_integral_v<U>) b.push_back(T::raw(x));
		else b.push_back(T::raw(x.val()));
	}
	return b;
}
template<class M, class T, class F>
std::vector<T> product(const std::vector<T> &a, const std::vector<T> &b, F mul) {
	if constexpr (std::is_same_v<T, M>) return mul(a, b);
	else {
		auto x = convert<M>(a);
		return convert<T>(&a == &b ? mul(x, x) : mul(x, convert<M>(b)));
	}
}
}

template<class T>
std::vector<T> convolution(const std::vector<T> &a, const std::vector<T> &b) {
	if constexpr (requires { T::mod(); T::raw(0); a[0].val(); }) {
		if constexpr (T::mod() == 998244353) return detail::product<mint>(a, b, fps_light_detail::multiply);
		else return detail::product<std::uint32_t>(a, b, [](const auto &x, const auto &y) {
			return ::convolution_mod<std::uint32_t, convolution_mod_detail::PortableBackend>(x, y, T::mod());
		});
	} else if constexpr (std::numeric_limits<T>::is_integer && sizeof(T) <= 8) return ::convolution_integer<T, convolution_mod_detail::PortableBackend>(a, b);
	else if constexpr (std::is_floating_point_v<T> || detail::IsComplex<T>::value) return convolution_fft(a, b);
	else return convolution_ring(a, b);
}
}

#ifndef CP_CONVOLUTION_API
#define CP_CONVOLUTION_API 1
using light_convolution::convolution;
#endif

#ifndef CP_MODULAR_CONVOLUTION_API
#define CP_MODULAR_CONVOLUTION_API 1
template<unsigned Mod, class T>
std::vector<T> convolution(const std::vector<T> &a, const std::vector<T> &b) {
	if constexpr (std::is_integral_v<T>) {
		auto c = ::convolution_mod(a, b, Mod);
		return {c.begin(), c.end()};
	} else {
		static_assert(Mod == T::mod());
		return ::convolution(a, b);
	}
}

inline auto convolution_ll(const std::vector<long long> &a, const std::vector<long long> &b) {
	return ::convolution_integer(a, b);
}
#endif

#endif
