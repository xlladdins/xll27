#pragma once
#include <bit>
#include <cstdint>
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
		// Convert handle in caller to pointer.
		static T* cc()
		{
			const OPER o = Excel(xlCoerce, Excel(xlfCaller));

			return o.xltype == xltypeNum ? to_pointer<T>(o.val.num) : nullptr;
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
			if (T* _p = cc()) {
				OPER _name = name(_p);
				// Evaluate to see if defined.
				// delete to_pointer<T>(Excel(xlfEvaluate, _name).val.num);
				// Undefine name.
			}			
			HANDLEX h = to_handle(p);
			// Define name for h.
			
		}
		operator HANDLEX() const 
		{ 
			return to_handle(p); 
		}
		T* get() const { return p; }
	};

} // namespace xll