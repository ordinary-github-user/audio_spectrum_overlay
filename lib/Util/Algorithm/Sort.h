#pragma once
#include <algorithm>
#include "../Assert.h"
#include "../Bits.h"
#include "../Concepts/FixSized.h"
#include "../Concepts/HasBeginEnd.h"
#include "../Concepts/Iterator.h"
#include "../Concepts/LinearContainer.h"
#include "../Concepts/Sig.h"
#include "../DataStructures/Allocator.h"
#include "../DataStructures/StaticVector.h"
#include "../ElementOf.h"
#include "../IndexTypeOf.h"
#include "../Inline.h"
#include "../Iota.h"
#include "../Macro/MovForward.h"
#include "../Macro/PlacementNew.h"
#include "../StaticAssert.h"
#include "MinMax.h"
namespace Algo
{
	enum class MergeSortType : u8 { top_down, bottom_up };
	template<class T>
	constexpr void mergesort_top_down_impl(T* pDst, T* pSrc, $UInt auto size, $Sig<bool(const T, const T)> auto&& compare)noexcept
	requires(__is_trivially_copyable(T))
	{
		using Index = std::remove_cvref_t<decltype(size)>;
		if (size < 2)return;
		const Index half{ static_cast<Index>(size / 2) };
		mergesort_top_down_impl(pSrc       , pDst       , static_cast<Index>(half       ), compare);
		mergesort_top_down_impl(pSrc + half, pDst + half, static_cast<Index>(size - half), compare);
		T*       pL   { pSrc };
		T*       pR   { pSrc + half };
		T* const pLEnd{ pR };
		T* const pREnd{ pSrc + size };
		while (pL != pLEnd && pR != pREnd)
			if (compare(*pR, *pL))CTOR_CONST_AT(pDst++, *pR++);
			else                  CTOR_CONST_AT(pDst++, *pL++);
		while (pL != pLEnd)       CTOR_CONST_AT(pDst++, *pL++);
		while (pR != pREnd)       CTOR_CONST_AT(pDst++, *pR++);
	}

	template<MergeSortType type, class T>
	requires(__is_trivially_copyable(T))
	constexpr void mergesort_impl(T* pBegin0, T* pBegin1, $UInt auto size, $Sig<bool(const T, const T)> auto&& compare)noexcept
	{
		if constexpr (type == MergeSortType::bottom_up)
		{
			using Index = UnsignedBytes<sizeof(size) == sizeof(void*) ? sizeof(size) : sizeof(size) * 2>;
			Index i{ 1 };
			for (; i < size; (i <<= 1), std::swap(pBegin0, pBegin1))
				for (Index offset{}; offset < size; offset += 2 * i)
				{
					T*       p{ pBegin1 + offset };
					T*       pL{ pBegin0 + offset };
					T*       pR{ pBegin0 + Algo::min(static_cast<Index>(offset + i), static_cast<Index>(size)) };
					T* const pLEnd{ pR };
					T* const pREnd{ pBegin0 + Algo::min(static_cast<Index>(offset + 2 * i), static_cast<Index>(size)) };
					while (pL != pLEnd && pR != pREnd)
						if (compare(*pR, *pL))CTOR_CONST_AT(p++, *pR++);
						else                  CTOR_CONST_AT(p++, *pL++);
					while (pL != pLEnd)       CTOR_CONST_AT(p++, *pL++);
					while (pR != pREnd)       CTOR_CONST_AT(p++, *pR++);
				}
			if (Bits::rightZeroCount(i) & 1)//odd swaps
				for (T* pEnd0{ pBegin0 + size }; pBegin0 != pEnd0; ++pBegin0, ++pBegin1)
					CTOR_CONST_AT(pBegin1, *pBegin0);
		}
		else if constexpr (type == MergeSortType::top_down)
		{
			using Index = std::remove_cvref_t<decltype(size)>;
			for (const Index i: iota_up(size))CTOR_CONST(pBegin1[i], pBegin0[i]);
			mergesort_top_down_impl(pBegin0, pBegin1, size, FWD(compare));
		}
	}

	template<MergeSortType type>
	INLINE constexpr void mergesort(auto&& container, auto&& compare)noexcept
	requires($LinearContainer<decltype(container)> && $Sig<decltype(compare), bool(const ElementOf<decltype(container)>, const ElementOf<decltype(container)>)>)
	{
		using Container = std::remove_cvref_t<decltype(container)>;
		using T = ElementOf<Container>;
		if constexpr ($FixSized<Container>)
		{
			static constexpr auto N{ static_size<Container> };
			using Index = Compact<N>;
			if constexpr (N > 1)
			{
				if constexpr (__is_trivially_copyable(T) && sizeof(T) <= 128)
				{
					union Buffer
					{
						T storage[N];
						INLINE constexpr Buffer()noexcept
						{
#if !defined(__cpp_trivial_union)
							if consteval { CTOR_CONST(storage); }
#endif
						}
						INLINE constexpr ~Buffer()noexcept {}
					}buffer;
					mergesort_impl<type>(container.data(), buffer.storage, container.size(), FWD(compare));
				}
				else
				{
					Index order[N];
					Index buffer[N];
					for (const Index i : iota<N>)order[i] = i;
					mergesort_impl<type>(order, buffer, N, [p = container.data(), &compare](Index l, Index r)LAMBDA_INLINE{ return compare(p[l], p[r]); });
					for (const Index i : iota<N>)
						if (order[i] != i)
						{
							T temp{ MOV(container[i]) };
							Index j{ i };
							for (;;)
							{
								const Index k{ order[j] };
								order[j] = j;
								if (k == i)
									break;
								container[j] = MOV(container[k]);
								j = k;
							}
							container[j] = MOV(temp);
						}
				}
			}
		}
		else
		{
			using Index = IndexOf<Container>;
			if (const Index size{ container.size() }; size > 1)
			{
				if constexpr (__is_trivially_copyable(T) && sizeof(T) <= 128)
				{
					T* pBuffer{ allocate<T>(size) };
					mergesort_impl<type>(container.data(), pBuffer, container.size(), FWD(compare));
					deallocate(pBuffer, size);
				}
				else
				{
					Index* buffer{ allocate<Index>(usize{ size }* 2) };
					Index* order{ buffer + size };
					for (const Index i : iota_up(size))CTOR_CONST_AT(order + i, i);
					mergesort_impl<type>(order, buffer, size, [p = container.data(), &compare](Index l, Index r)LAMBDA_INLINE{ return compare(p[l], p[r]); });
					for (const Index i : iota_up(size))
						if (order[i] != i)
						{
							T temp{ MOV(container[i]) };
							Index j{ i };
							for (;;)
							{
								const Index k{ order[j] };
								order[j] = j;
								if (k == i)
									break;
								container[j] = MOV(container[k]);
								j = k;
							}
							container[j] = MOV(temp);
						}
					deallocate(buffer, usize{ size } * 2);
				}
			}
		}
	}

	template<$HasBeginEnd Container>
	INLINE constexpr bool is_sorted(Container&& container, $Sig<bool(const ElementOf<Container>, const ElementOf<Container>)> auto&& compare)noexcept
	{
		return std::is_sorted(container.begin(), container.end(), FWD(compare));
	}

	template<$HasBeginEnd Container>
	INLINE constexpr void sort(Container&& container, $Sig<bool(const ElementOf<Container>, const ElementOf<Container>)> auto&& compare)noexcept
	{
		std::sort(container.begin(), container.end(), FWD(compare));
	}

	template<$LinearContainer Container>
	INLINE constexpr void quicksort(Container&& container, $Sig<bool(const ElementOf<Container>, const ElementOf<Container>)> auto&& compare)noexcept
	{
		using Element = ElementOf<Container>;
		using Iter = std::remove_cvref_t<decltype(container.begin())>;
		struct Entry { Iter begin, end; };
		if constexpr ($FixSized<Container>)
		{
			if constexpr (static_size<Container> > 1)
			{
				StaticVector<Entry, static_size<Container>> stack;
				stack.emplace_back(container.begin(), container.end());
				while (!stack.empty())
				{
					const auto [begin, end] {stack.back()};
					stack.pop_back();
					if (end - begin > 1)
					{
						const Iter iPivot{ end - 1 };
						Iter i{ begin };
						if constexpr (__is_trivially_copyable(Element) && sizeof(Element) <= sizeof(void*))
						{
							const Element pivot{ *iPivot };
							for (Iter j{ begin }; j != iPivot; ++j)
								if (compare(*j, pivot))
								{
									std::swap(*i, *j);
									++i;
								}
						}
						else
						{
							for (Iter j{ begin }; j != iPivot; ++j)
								if (compare(*j, *iPivot))
								{
									std::swap(*i, *j);
									++i;
								}
						}
						std::swap(*i, *iPivot);
						stack.emplace_back(begin, i);
						stack.emplace_back(i + 1, end);
					}
				}
			}
		}
		else static_assert(0, "not implemented");
	}

	template<class Iter>
	constexpr void quicksort_recursive(Iter begin, Iter end, $Sig<bool(const std::remove_cvref_t<decltype(*std::declval<Iter>())>, const std::remove_cvref_t<decltype(*std::declval<Iter>())>)> auto&& compare)noexcept
	requires(requires{++begin < end;})
	{
		using Element = std::remove_cvref_t<decltype(*std::declval<Iter>())>;
		if (end - begin > 1)
		{
			const Iter iPivot{ end - 1 };
			Iter i{ begin };
			if constexpr (__is_trivially_copyable(Element) && sizeof(Element) <= sizeof(void*))
			{
				const Element pivot{ *iPivot };
				for (Iter j{ begin }; j != iPivot; ++j)
					if (compare(*j, pivot))
					{
						std::swap(*i, *j);
						++i;
					}
			}
			else
			{
				for (Iter j{ begin }; j != iPivot; ++j)
					if (compare(*j, *iPivot))
					{
						std::swap(*i, *j);
						++i;
					}
			}
			std::swap(*i, *iPivot);
			quicksort_recursive(begin, i, FWD(compare));
			quicksort_recursive(i + 1, end, FWD(compare));
		}
	}

	template<$LinearContainer Container>
	INLINE constexpr void quicksort_recursive(Container&& container, $Sig<bool(const ElementOf<Container>, const ElementOf<Container>)> auto&& compare)noexcept
	{
		quicksort_recursive(container.begin(), container.end(), FWD(compare));
	}

	template<$HasBeginEnd Container>
	INLINE constexpr void stable_sort(Container&& container, $Sig<bool(const ElementOf<Container>, const ElementOf<Container>)> auto&& compare)noexcept
	{
		if consteval{ mergesort<MergeSortType::bottom_up>(FWD(container),                     FWD(compare)); }
		else        { std::stable_sort                   (container.begin(), container.end(), FWD(compare)); }
	}

	//after sortAByB, both a and b are sorted
	template<$LinearContainer ContainerA, $LinearContainer ContainerB>
	INLINE constexpr void sortAByB(ContainerA&& a, ContainerB&& b, $Sig<bool(const ElementOf<ContainerB>, const ElementOf<ContainerB>)> auto&& compare)noexcept
	{
		//using A = ElementOf<ContainerA>;
		//using B = ElementOf<ContainerB>;
		using IndexA = IndexOf<ContainerA>;
		using IndexB = IndexOf<ContainerB>;
		STATIC_ASSERT($UInt<IndexA>);
		STATIC_ASSERT($UInt<IndexB>);
		using Index = std::conditional_t<sizeof(IndexA) <= sizeof(IndexB), IndexA, IndexB>;
		ASSERT(a.size() == b.size());
		[pA = a.data(), pB = b.data(), &compare](this auto&& self, Index l, Index r)//quicksort [l,r)
		{
			if (r <= l + Index{ 1 })return;
			//move pivot (middle) to end-1
			const Index mid{ static_cast<Index>(l + (r - l) / 2) };
			std::swap(pB[mid], pB[r - Index{ 1 }]);
			std::swap(pA[mid], pA[r - Index{ 1 }]);
			// partition [l..r-1) around pivot pB[r-1]
			Index store{ l };
			for (Index k{ l }; k < r - Index{ 1 }; ++k)
				if (compare(pB[k], pB[r - Index{ 1 }]))
				{
					std::swap(pB[k], pB[store]);
					std::swap(pA[k], pA[store]);
					++store;
				}
			//put pivot into its final place
			std::swap(pB[store], pB[r - Index{ 1 }]);
			std::swap(pA[store], pA[r - Index{ 1 }]);
			self(l, store);
			self(store + Index{ 1 }, r);
		}({}, static_cast<Index>(a.size()));
	}
}

#include <array>
#include <string_view>
namespace details::SortTests
{
	struct S
	{
		i32 i;
		std::string_view s;
	};

	STATIC_ASSERT([]static
	{
		std::array arr{ S{2,"a"},S{2,"b"},S{1,"c"},S{4,"d"},S{1,"e"},S{4,"f"},S{5,"g"},S{2,"h"},S{3,"j"},S{4,"k"} };
		Algo::stable_sort(arr, [](const S& l, const S& r)static{return l.i < r.i; });
		return arr[0].i == 1 && arr[0].s == "c"
			&& arr[1].i == 1 && arr[1].s == "e"
			&& arr[2].i == 2 && arr[2].s == "a"
			&& arr[3].i == 2 && arr[3].s == "b"
			&& arr[4].i == 2 && arr[4].s == "h"
			&& arr[5].i == 3 && arr[5].s == "j"
			&& arr[6].i == 4 && arr[6].s == "d"
			&& arr[7].i == 4 && arr[7].s == "f"
			&& arr[8].i == 4 && arr[8].s == "k"
			&& arr[9].i == 5 && arr[9].s == "g";
	}());
}