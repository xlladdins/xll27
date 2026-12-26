// xlsref.h - A single reference to a range for cells.
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.
#pragma once
#pragma once
#include "xlbits.h"

namespace xll {

	constexpr bool operator==(const XLREF& lhs, const XLREF& rhs)
	{
		return lhs.rwFirst == rhs.rwFirst && lhs.rwLast == rhs.rwLast
			&& lhs.colFirst == rhs.colFirst && lhs.colLast == rhs.colLast;
	}
	constexpr bool operator==(const XLREF12& lhs, const XLREF12& rhs)
	{
		return lhs.rwFirst == rhs.rwFirst && lhs.rwLast == rhs.rwLast
			&& lhs.colFirst == rhs.colFirst && lhs.colLast == rhs.colLast;
	}

	constexpr RW rows(const XLREF& ref)
	{
		return ref.rwLast - ref.rwFirst + 1;
	}
	constexpr COL columns(const XLREF& ref)
	{
		return ref.colLast - ref.colFirst + 1;
	}
	constexpr auto size(const XLREF& ref)
	{
		return rows(ref) * columns(ref);
	}

	constexpr RW rows(const XLREF12& ref)
	{
		return ref.rwLast - ref.rwFirst + 1;
	}
	constexpr COL columns(const XLREF12& ref)
	{
		return ref.colLast - ref.colFirst + 1;
	}
	constexpr auto size(const XLREF12& ref)
	{
		return rows(ref) * columns(ref);
	}

	// A single reference to a range of cells.
	struct SRef : public XLREF12 {
		constexpr SRef(const XLREF12& ref) noexcept
			: XLREF12(ref)
		{}
		constexpr SRef(RW first, COL last, RW width = 1, COL height = 1) noexcept
			: XLREF12{ .rwFirst = first, .rwLast = first + width - 1, .colFirst = last, .colLast = last + height - 1 }
		{}
		constexpr SRef& translate(RW rows, COL cols)
		{
			rwFirst += rows;
			rwLast += rows;
			colFirst += cols;
			colLast += cols;
			return *this;
		}
	};

	constexpr SRef translate(const SRef& ref, RW x, RW y)
	{
		return SRef(ref).translate(x, y);
	}

	// Promote XLREF12 to XLOPER12.
	constexpr XLOPER12 Ref(const XLREF12& ref)
	{
		return XLOPER12{ .val{ .sref = { .ref = ref } }, .xltype = xltypeSRef };
	}
	// Extract sref from XLOPER12.
	constexpr XLREF12 Ref(const XLOPER12& x)
	{
		// ensure(xltype(x) == xltypeSRef);
		return x.val.sref.ref;
	}

#ifdef _DEBUG
	static_assert(SRef(XLREF12{ .rwFirst = 1, .rwLast = 2, .colFirst = 3, .colLast = 4 }) == SRef(1, 3, 2, 2),
		"Ref constructor failed");
	static_assert(XLREF12{ .rwFirst = 1, .rwLast = 2, .colFirst = 3, .colLast = 4 } == SRef(1, 3, 2, 2),
		"Ref constructor failed");
	static_assert(translate(SRef(1, 2), 3, 4) == SRef(1, 2).translate(3, 4), "Ref translate failed");
	
	static_assert(translate(SRef(1, 2), 3, 4) == SRef(1, 2).translate(3, 4), "Ref translate failed");

	static_assert(Ref(Ref(SRef(1, 2))) == SRef(1, 2), "SRef failed");
#endif // _DEBUG

} // namespace xll
