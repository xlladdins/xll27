// fms_view.h - Contiguous array of UTF-8 characters with parse error handling.
// The length is negative if there is a parse error.
// Parsing modifies the view to point to the next character after the parsed value.
#include <string_view>

namespace fms {

	class view {
		char8_t* v;
		int len;
	public:
		constexpr view()
			: v(nullptr), len(0)
		{}
		/*
		// null terminated string.
		constexpr view(const char8_t* v)
			: v(const_cast<char8_t*>(v)), len(static_cast<int>(std::strlen(reinterpret_cast<const char*>(v))))
		{}
		// ASCII
		view(char* v)
			: v(reinterpret_cast<char8_t*>(v)), len(static_cast<int>(std::strlen(v)))
		{}
		constexpr view(std::string_view sv)
			: v(const_cast<char8_t*>(reinterpret_cast<const char8_t*>(sv.data()))), len(static_cast<int>(sv.size()))
		{}
		*/	
		constexpr view(const char8_t* v, int len)
			: v(const_cast<char8_t*>(v)), len(len)
		{}
		template<size_t N>
		constexpr view(const char8_t(&v)[N])
			: v(const_cast<char8_t*>(v)), len(N - 1)
		{}

		// Parse error is indicated by negative length.
		constexpr bool ok() const
		{
			return len > 0;
		}
		constexpr operator bool() const
		{
			return ok();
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
			return ok() ? *v : 0;
		}

		constexpr const char8_t* begin() const
		{
			return v;
		}
		constexpr const char8_t* end() const
		{
			return v + std::abs(len);
		}

		constexpr char8_t* data() const
		{
			return v;
		}
		constexpr int size() const
		{
			return len;
		}

		// Works right with error messages.
		constexpr std::basic_string_view<char8_t> str() const
		{
			return std::basic_string_view<char8_t>(v, std::abs(len));
		}

		// increment by one UTF-8 codepoint
		constexpr view& operator++()
		{
			if (len >= 1 && *v < 0x80) {
				++v;
				--len;
			}
			else if (len >= 2 && (*v & 0xE0) == 0xC0) {
				v += 2;
				len -= 2;
			}
			else if (len >= 3 && (*v & 0xF0) == 0xE0) {
				v += 3;
				len -= 3;
			}
			else if (len >= 4 && (*v & 0xF8) == 0xF0) {
				v += 4;
				len -= 4;
			}
			else {
				error();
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
				if (len > 0 && *v == *str) {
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
			while (len > 0 && (*v == u8' ' || *v == u8'\t' || *v == u8'\n' || *v == u8'\r')) {
				++(*this);
			}

			return *this;
		}
	};
#ifdef _DEBUG
	static_assert(!view().ok()); // empty view is not ok
	static_assert(view(u8"Hi").ok());

	constexpr auto xxx = view(u8"Hi");
#endif // _DEBUG
} // namespace fms
