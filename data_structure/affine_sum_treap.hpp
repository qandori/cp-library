#ifndef AFFINE_SUM_TREAP_HPP
#define AFFINE_SUM_TREAP_HPP

#include "../components/block_treap.hpp"
#include "../components/affine_treap_block.hpp"
#include "../math/mint.hpp"

namespace reversible_treap_detail {
template<class T>
struct AffineSum {
	using F = range_affine_detail::Affine<T>;
	static T op(T x, T y) { return x + y; }
	static T e() { return T(0); }
	static T mapping(F f, T x, int n) { return T(F::product(f.a, x) + F::product(f.b, T(n))); }
};

#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<class T, auto op, auto e, auto mapping, auto composition, auto id>
	requires (range_affine_detail::Affine<T>::supported || std::is_same_v<T, std::uint64_t>)
		&& std::is_same_v<Storage<T, op, e, range_affine_detail::Affine<T>, mapping, composition, id>,
			Storage<T, AffineSum<T>::op, AffineSum<T>::e, range_affine_detail::Affine<T>, AffineSum<T>::mapping,
				range_affine_detail::Affine<T>::composition, range_affine_detail::Affine<T>::id>>
struct Storage<T, op, e, range_affine_detail::Affine<T>, mapping, composition, id> {
	static constexpr bool packed = true;
	static constexpr int width = std::is_same_v<T, std::uint64_t> ? 640 : 1088;
	using Leaf = std::conditional_t<std::is_same_v<T, std::uint64_t>, WideBlock<width, width * 1024>, AffineBlock<T, width, width * 1024>>;
};
#endif
}

template<class T = mint>
using AffineSumTreap = LazyReversibleTreap<T, reversible_treap_detail::AffineSum<T>::op,
	reversible_treap_detail::AffineSum<T>::e, range_affine_detail::Affine<T>, reversible_treap_detail::AffineSum<T>::mapping,
	range_affine_detail::Affine<T>::composition, range_affine_detail::Affine<T>::id, true>;

#endif
