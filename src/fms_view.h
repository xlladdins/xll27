// fms_view.h - Contiguous array of UTF-8 characters with parse error handling.
// The length is negative if there is a parse error.
// Parsing modifies the view to point to the next character after the parsed value.
#include <string_view>
#include <utility>

namespace fms {

	// Next UTF-8 codepoint.
	constexpr int utf8next(const char8_t* p)
	{
		if (!p) return 0;
		return (*p < 0x80) ? 1 
			: ((*p & 0xE0) == 0xC0) ? 2 
			: ((*p & 0xF0) == 0xE0) ? 3 
			: ((*p & 0xF8) == 0xF0) ? 4 
			: -1;
	}

	// constexpr null terminated string length.
	constexpr int strlen(const char8_t* s, int len = 0)
	{
		while (s && *s++) {
			++len;
		}
		return len;
	}

	class view {
		char8_t* ptr;
		int len;
	public:
		constexpr view()
			: ptr(nullptr), len(0)
		{}
		/*
		// null terminated string.
		constexpr view(const char8_t* ptr)
			: ptr(const_cast<char8_t*>(ptr)), len(static_cast<int>(std::strlen(reinterpret_cast<const char*>(ptr))))
		{}
		// ASCII
		view(char* ptr)
			: ptr(reinterpret_cast<char8_t*>(ptr)), len(static_cast<int>(std::strlen(ptr)))
		{}
		constexpr view(std::string_view sv)
			: ptr(const_cast<char8_t*>(reinterpret_cast<const char8_t*>(sv.data()))), len(static_cast<int>(sv.size()))
		{}
		*/	
		// null terminated string
		constexpr view(char8_t* ptr)
			: ptr(ptr), len(strlen(ptr))
		{}
		constexpr view(const char8_t* ptr, int len)
			: ptr(const_cast<char8_t*>(ptr)), len(len)
		{}
		template<size_t N>
		constexpr view(const char8_t(&ptr)[N])
			: ptr(const_cast<char8_t*>(ptr)), len(N - 1)
		{}

		// Parse error is indicated by negative length.
		constexpr bool ok() const
		{
			return len >= 0;
		}
		constexpr operator bool() const
		{
			return len > 0;
		}
		// Turn ok into error. Leave error as error. 
		constexpr view& error()
		{
			if (len > 0) {
				len = -len;
			}
			return *this;
		}
		constexpr view& reset()
		{
			if (len < 0) {
				len = -len;
			}
			return *this;
		}

		// Return the current character or 0 if parse error.
		constexpr char8_t operator*() const
		{
			return len > 0 ? *ptr : 0;
		}

		constexpr const char8_t* begin() const
		{
			return ptr;
		}
		constexpr const char8_t* end() const
		{
			return ptr + std::abs(len);
		}

		constexpr char8_t* data() const
		{
			return ptr;
		}
		constexpr int size() const
		{
			return len;
		}

		// Works right with error messages.
		constexpr std::basic_string_view<char8_t> str() const
		{
			return std::basic_string_view<char8_t>(ptr, std::abs(len));
		}

		// increment by one UTF-8 codepoint
		constexpr view& operator++()
		{
			int cp = utf8next(ptr);
			if (cp > len) {
				error();
			}
			else {
				ptr += cp;
				len -= cp;
			}

			return *this;
		}
		constexpr view operator++(int)
		{
			view tmp(*this);
			++(*this);
			return tmp;
		}
		constexpr view& operator+=(int n)
		{
			if (n < 0) {
				error();
				return *this;
			}
			while (len > 0 && n--) {
				++(*this);
			}
			if (n != 0) {
				error();
			}

			return *this;
		}

		// Consume initial null terminated str.
		constexpr view& eat(const char8_t* str)
		{
			while (*str) {
				if (len > 0 && *ptr == *str) {
					++(*this);
				}
				else {
					error();
					break;
				}
				++str;
			}
			return *this;
		}
		// Eat initial whitespace characters: space, tab, newline, carriage return.
		constexpr view& trim()
		{
			while (len > 0 && (*ptr == u8' ' || *ptr == u8'\t' || *ptr == u8'\n' || *ptr == u8'\r')) {
				++(*this);
			}

			return *this;
		}
	};
#ifdef _DEBUG
	static_assert(view().ok()); // empty view is not ok
	static_assert(view(u8"Hi").ok());

	constexpr auto xxx = view(u8"Hi");
#endif // _DEBUG
} // namespace fms
