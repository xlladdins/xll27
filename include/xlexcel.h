// xlexcel.h - Excel* functions
// Copyright (c) KALX, LLC. All rights reserved. No warranty is made.
#pragma once
#include <span>
#include <utility>
#include <vector>
#include "xloper.h"

// https://learn.microsoft.com/en-us/office/client-developer/excel/calling-into-excel-from-the-dll-or-xll#return-values 
// xlretXXX, description
#define XLL_RET_TYPE(X)                                                      \
	X(Success,                "success")                                \
	X(Abort,                  "macro halted")                           \
	X(InvXlfn,                "invalid function number")                \
	X(InvCount,               "invalid number of arguments")            \
	X(InvXloper,              "invalid OPER structure")                 \
	X(StackOvfl,              "stack overflow")                         \
	X(Failed,                 "command failed")                         \
	X(Uncalced,               "uncalculated cell")                      \
	X(NotThreadSafe,          "not allowed during multi-threaded calc") \
	X(InvAsynchronousContext, "invalid asynchronous function handle")   \
	X(NotClusterSafe,         "not supported on cluster")               \

namespace xll {

	constexpr std::string_view xlret_description(int ret) noexcept
	{
#define XLL_RET(a,b) if (ret == xlret##a) return std::string_view(b);
		XLL_RET_TYPE(XLL_RET)
#undef XLL_RET
			return std::string_view("xlret type unknown");
	}
#ifdef _DEBUG
	static_assert(xlret_description(xlretSuccess) == "success");
#endif // _DEBUG

	// Add a layer of pointer indirection for the Excel12v function.
	inline OPER Excelv(int fn, const XLOPER12& xs)
	{
		_XLOPER12 res;
	
		int ret = xlretSuccess;
		if (xltype(xs) != xltypeMulti) {
			LPXLOPER12 pxs[1] = { const_cast<LPXLOPER12>(&xs) };
			ret = ::Excel12v(fn, &res, 1, pxs);
		}
		else {
			std::vector<LPXLOPER12> pxs(size(xs));
			for (size_t i = 0; i < size(xs); ++i) {
				LPXLOPER12 pxsi = xs.val.array.lparray + i;
				// Replace Nil by Missing.
				if (xltype(*pxsi) == xltypeNil) {
					pxs[i] = const_cast<LPXLOPER12>(&Missing);
				}
				else {
					pxs[i] = xs.val.array.lparray + i;
				}
			}
			ret = ::Excel12v(fn, &res, size(xs), pxs.data());
				}
		if (ret != xlretSuccess) {
			throw fms::error(xlret_description(ret));
		}

		return res; // may be xltypeErr
	}

	template<class... Ts>
	inline OPER Excel(int fn, Ts&&... ts)
	{
		std::vector<OPER> os;
		os.reserve(sizeof...(ts));
		(os.emplace_back(std::forward<Ts>(ts)), ...);

		return Excelv(fn, Multi12(1, static_cast<COL>(os.size()), os.data()));
	}

} // namespace xll
