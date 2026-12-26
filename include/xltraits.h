// xltraits.h - Specialize pre and post 2007 Excel data types
// Copyright (c) KALX, LLC. All rights reserved. No warranty is made.

// Top level include.
#pragma once
#include <concepts>
#include <stdexcept>
#include <type_traits>
#define NOMINMAX
#define WINDOWS_LEAN_AND_MEAN                   
#include <Windows.h>
#include "XLCALL.H"	
#include "fms_error.h"

namespace xll {

	// Excel character types for xltypeStr.
	template<class C>
	concept is_char_t = std::same_as<C, CHAR> || std::same_as<C, XCHAR>;
#ifdef _DEBUG
	static_assert(is_char_t<CHAR>, "is_char_t failed for CHAR");
	static_assert(is_char_t<XCHAR>, "is_char_t failed for XCHAR");
	static_assert(is_char_t<WCHAR>, "is_char_t failed for WCHAR");
	static_assert(is_char_t<wchar_t>, "is_char_t failed for wchar_t");
	static_assert(!is_char_t<int>, "is_char_t failed for int");
#endif // _DEBUG

} // namespace xll
