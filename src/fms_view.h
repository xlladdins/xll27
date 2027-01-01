// fms_view.h - Contiguous array of UTF-8 characters with parse error handling.
// The length is negative if there is a parse error.
// Parsing modifies the view to point to the next character after the parsed value.
#include <algorithm>
#include <concepts>
#include <string_view>
#include <type_traits>
#include <utility>

namespace fms {

	// Some not yet constexpr functions
	
	// Number of bytes in a UTF-8 codepoint.
	constexpr int utf8bytes(const char8_t* p) noexcept
	{
		if (!p || !*p) return 0;
		return (*p < 0x80) ? 1
			: ((*p & 0xE0) == 0xC0) ? 2
			: ((*p & 0xF0) == 0xE0) ? 3
			: ((*p & 0xF8) == 0xF0) ? 4
			: -1;
	}
#ifdef _DEBUG
	static_assert(0 == utf8bytes(nullptr));
	static_assert(0 == utf8bytes(u8""));
	static_assert(1 == utf8bytes(u8"A"));
	static_assert(2 == utf8bytes(u8"é")); // C3 A9
	static_assert(3 == utf8bytes(u8"€")); // E2 82 AC
	static_assert(4 == utf8bytes(u8"😀")); // F0 9F 98 80
#endif // _DEBUG

	// constexpr nul
	// l terminated string length.
	constexpr int strlen(const char8_t* s, int len = 0) noexcept
	{
		if (!s) return 0;
		while (*s++) {
			++len;
		}
		return len;
	}
	// First occurrence of character in null terminated string.
	constexpr const char8_t* strchr(const char8_t* s, char8_t c) noexcept
	{
		if (!s) return nullptr;
		while (*s) {
			if (*s == c) {
				return s;
			}
			++s;
		}
		return nullptr;
	}
#ifdef _DEBUG
	static_assert(nullptr == strchr(nullptr, u8'A'));
	static_assert(nullptr == strchr(u8"Hello", u8'X'));
	static_assert(*strchr(u8"Hello", u8'l') == u8'l');
#endif // _DEBUG

	template<std::integral T>
	constexpr T abs(T x) noexcept
	{
		return x < 0 ? -x : x;
	}

	class view {
		char8_t* ptr;
		int len;
	public:
		constexpr view() noexcept
			: ptr(nullptr), len(0)
		{}
		constexpr view(char8_t* ptr, int len)
			: ptr(ptr), len(len)
		{}
		// null terminated string
		constexpr view(char8_t* ptr)
			: view(ptr, strlen(ptr))
		{}
		template<size_t N>
		constexpr view(char8_t(&ptr)[N])
			: ptr(ptr, len(N - 1))
		{}
		view(const view&) noexcept = default;
		view& operator=(const view&) noexcept = default;
		view(view&&) noexcept = default;
		view& operator=(view&&) noexcept = default;
		~view() noexcept = default;

		constexpr auto operator<=>(const view& v) const
		{
			return std::lexicographical_compare_three_way(begin(), end(), v.begin(), v.end());
		}

		// Parse error is indicated by negative length.
		constexpr bool ok() const noexcept
		{
			return len >= 0;
		}
		constexpr operator bool() const noexcept
		{
			return len > 0;
		}
		// Turn ok into error. Leave error as error. 
		constexpr view& error() noexcept
		{
			if (len > 0) {
				len = -len;
			}
			return *this;
		}
		// Reset the error.
		constexpr view& reset() noexcept
		{
			if (len < 0) {
				len = -len;
			}
			return *this;
		}

		// Return the current character or 0 if parse error.
		constexpr char8_t operator*() const noexcept
		{
			return ptr && len > 0 ? *ptr : 0;
		}

		constexpr const char8_t* begin() const noexcept
		{
			return ptr;
		}
		constexpr const char8_t* end() const noexcept
		{
			return ptr + std::abs(len);
		}

		constexpr char8_t* data() const noexcept
		{
			return ptr;
		}
		constexpr int size() const noexcept
		{
			return len;
		}

		// Works right with error messages.
		constexpr std::basic_string_view<char8_t> str() const noexcept
		{
			return std::basic_string_view<char8_t>(ptr, abs(len));
		}

		// increment by one UTF-8 codepoint
		constexpr view& operator++() noexcept
		{
			int cp = utf8bytes(ptr);
			if (cp > abs(len) || cp < 0) {
				error();
			}
			else {
				if (len > 0) {
					ptr += cp;
					len -= cp;
				}
				else if (len < 0){
					ptr += -cp;
					len -= -cp;
				}
			}

			return *this;
		}
		constexpr view operator++(int) noexcept
		{
			view tmp(*this);
			++(*this);
			return tmp;
		}
		constexpr view& operator+=(int n) noexcept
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
		constexpr view& eat(const char8_t* str) noexcept
		{
			if (!str) {
				error();
				return *this;
			}
			while (*str) {
				if (len > 0 && *ptr == *str) {
					++(*this);
					++str;
				}
				else {
					error();
					break;
				}
			}
			if (!*str) {
				error();
			}
			return *this;
		}
		// Eat initial whitespace characters: space, tab, newline, carriage return.
		constexpr view& trim() noexcept
		{
			static constexpr char8_t whitespace[] = u8" \t\n\r";
			
			while (len > 0 && strchr(whitespace, *ptr)) {
				++ptr;
				--len;
			}
	
			return *this;
		}
	};
#ifdef _DEBUG
	static_assert(view().ok()); // empty view ok
	static_assert(!view()); // empty view false
	static_assert(view(u8"Hi").size() == 2);
	constexpr auto xxx = view(u8" \t\n\rHi").trim();
	static_assert(view(u8"Hi").str() == u8"Hi");
	//static_assert(view(u8" Hi ").trim().str() == u8"Hi");
#endif // _DEBUG
} // namespace fms
