#pragma once
#include <bit>
#include <cstdint>
#include <flat_set>
#include <limits>
#include "xlargs.h"

static_assert(sizeof(std::uintptr_t) == sizeof(double), "uintptr_t and double must be the same size");
static_assert(sizeof(void*) == sizeof(double), "void* and double must be the same size");

// handle data type
using HANDLEX = double;
constexpr HANDLEX INVALID_HANDLEX = std::numeric_limits<HANDLEX>::quiet_NaN();

namespace xll {

	constexpr auto XLL_HANDLEX = XLL_DOUBLE;
	
	// Convert a pointer to a handle.
	template<class T>
	constexpr HANDLEX to_handle(T* p)
	{
		// first 16 bits of p are 0 and 2^(64 - 16) = 2^48
		// doubles exactly represent integers < 2^53
		return std::bit_cast<HANDLEX>(reinterpret_cast<uintptr_t>(p));
	}
	// Convert a handle to a pointer.
	template<class T>
	constexpr T* to_pointer(HANDLEX h)
	{
		return reinterpret_cast<T*>(std::bit_cast<std::uintptr_t>(h));
	}

#ifdef _DEBUG
	static_assert(to_handle<int>(0) == 0);
	static_assert(to_pointer<int>(0) == nullptr);
#endif // _DEBUG

	// TODO: safe pointers

	template<class T>
	class handle {
		static std::flat_set<T*> ptrs; // list of pointers to check for duplicates
		// See if caller is a known handle and return pointer if so.
		static T* lookup()
		{
			XLOPER12 caller, coerce;
			ensure(xlretSuccess == Excel12(xlfCaller, &caller, 0));
			ensure(xlretSuccess == Excel12(xlCoerce, &coerce, 1, &caller));

			return coerce.xltype == xltypeNum ? to_pointer<T>(coerce.val.num) : nullptr;
		}
		static OPER name(T* p)
		{
			return OPER(L"handle_").append(OPER(to_handle(p)));
		}

		T* p;
	public:
		handle() : p(nullptr) {}
		explicit handle(T* ptr) 
			: p(ptr) 
		{
			ptrs.insert(p);
			if (T* _p = lookup()) {
				delete p;
			}			
		}
		explicit handle(HANDLEX h) : p(to_pointer<T>(h)) 
		{
			if (!ptrs.contains(p)) {
				p = nullptr;
			}
		}
		operator HANDLEX() const 
		{ 
			return to_handle(p); 
		}
		T* get() const { return p; }
	};

} // namespace xll