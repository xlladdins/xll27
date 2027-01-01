// fms_view.h - Contiguous array of UTF-8 characters with parse error handling.
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.
// The length is negative if there is a parse error.
// Parsing modifies the view to point to the next character after the parsed value.
#include <algorithm>
#include <concepts>
#include <string_view>
#include <type_traits>
#include <utility>

namespace fms {

	// Number of bytes in a UTF-8 codepoint.
	constexpr int utf8bytes(const char* p) noexcept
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
	static_assert(0 == utf8bytes(""));
	static_assert(1 == utf8bytes("A"));
	static_assert(2 == utf8bytes("é")); // C3 A9
	static_assert(3 == utf8bytes("€")); // E2 82 AC
	static_assert(4 == utf8bytes("😀")); // F0 9F 98 80
#endif // _DEBUG

	constexpr unsigned int hex_value(char c) noexcept
	{
		return (c >= '0' && c <= '9') ? c - '0'
			: (c >= 'a' && c <= 'f') ? c - 'a' + 10
			: (c >= 'A' && c <= 'F') ? c - 'A' + 10
			: -1; // 0xFFFFFFFF; use max unsigned int to indicate error
	}
#ifdef _DEBUG
	static_assert(0 == hex_value('0'));
	static_assert(9 == hex_value('9'));
	static_assert(10 == hex_value('a'));
	static_assert(15 == hex_value('f'));
	static_assert(10 == hex_value('A'));
	static_assert(15 == hex_value('F'));
	static_assert(-1 == hex_value('g'));
	static_assert(-1 == hex_value('G'));
	static_assert(-1 == hex_value(' '));
#endif // _DEBUG

	class view {
		std::string_view str_;
		bool err_;
	public:
		constexpr view() noexcept
			: str_(), err_(false)
		{}
		constexpr view(const char* ptr, int len)
			: str_(ptr, len), err_(false)
		{}
		// null terminated string
		constexpr view(const char* ptr)
			: str_(ptr), err_(false)
		{}
		template<size_t N>
		constexpr view(const char(&ptr)[N])
			: str_(ptr, N - 1), err_(false)
		{}
		view(const view&) noexcept = default;
		view& operator=(const view&) noexcept = default;
		view(view&&) noexcept = default;
		view& operator=(view&&) noexcept = default;
		~view() noexcept = default;

		constexpr auto operator<=>(const view& v) const
		{
			return str_.compare(v.str_);
		}
		constexpr bool operator==(const view& v) const
		{
			return str_ == v.str_;
		}

		// Not an error and not empty.
		constexpr bool ok() const noexcept
		{
			return !err_ && !str_.empty();
		}
		// Turn into error. Leave error as error. 
		constexpr view& error() noexcept
		{
			if (!err_) {
				err_ = true;
			}
			return *this;
		}
		// Reset the error.
		constexpr view& reset() noexcept
		{
			if (err_) {
				err_ = false;
			}
			return *this;
		}

		constexpr operator bool() const noexcept
		{
			return !err_;
		}

		// Return the current character or 0 if parse error.
		constexpr char operator*() const noexcept
		{
			return !err_ && !str_.empty() ? *str_.data() : 0;
		}

		constexpr const auto begin() const noexcept
		{
			return str_.begin();
		}
		constexpr const auto end() const noexcept
		{
			return str_.end();
		}

		constexpr const char* data() const noexcept
		{
			return str_.data();
		}
		constexpr size_t size() const noexcept
		{
			return str_.size();
		}

		constexpr std::string_view str() const noexcept
		{
			return str_;
		}

		// increment by one UTF-8 codepoint
		constexpr view& operator++() noexcept
		{
			int cp = utf8bytes(str_.data());
			if (cp > str_.size() || cp < 0) {
				error();
			}
			else {
				if (cp) str_ = str_.substr(cp);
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
			while (!str_.empty() && n) {
				++(*this);
				--n;
			}
			if (n != 0) {
				error();
			}

			return *this;
		}

		// Consume initial null terminated str.
		constexpr view& eat(const char* str) noexcept
		{
			if (!str) {
				error();
				return *this;
			}
			while (*str) {
				if (!str_.empty() && *str_.data() == *str++) {
					++(*this);
				}
				else {
					error();
					break;
				}
			}
			if (*str) {
				error();
			}
			return *this;
		}
		constexpr bool starts_with(const char* str) const noexcept
		{
			return str && str_.starts_with(str);
		}
		// Eat initial whitespace characters: space, tab, newline, carriage return.
		constexpr view& trim(const char* whitespace = " \t\n\r") noexcept
		{
			str_ = str_.substr(str_.find_first_not_of(whitespace));
	
			return *this;
		}
		// Return the next 4 hex digits as an unsigned int or -1 if parse error.
		constexpr unsigned int read_hex4()
		{
			unsigned int value = 0;
			for (size_t i = 0; i < 4; ++i) {
				if (!ok()) return static_cast<unsigned int>(-1);
				int v = hex_value(operator*());
				if (v == -1) {
					error();
					return static_cast<unsigned int>(-1);
				}
				operator++();
				value = (value << 4) | v;
			}
			return value;
		}
	};
#ifdef _DEBUG
	static_assert(!view().ok()); // empty view ok
	static_assert(view()); // empty view ok
	static_assert(!view().error()); // error view not ok)
	static_assert(*view("") == '\0');
	static_assert(*view("A") == 'A');
	static_assert(*(view("A").error()) == '\0');
	static_assert(view("Hi").size() == 2);
	static_assert(view("Hi").str() == "Hi");
	static_assert(view(" Hi").trim().str() == "Hi");
	static_assert(view("0000").read_hex4() == 0);
	static_assert(view("1234").read_hex4() == 0x1234);
	static_assert(view("abcd").read_hex4() == 0xabcd);
	static_assert(view("ABCD").read_hex4() == 0xABCD);
	static_assert(view("0fFf").read_hex4() == 0x0fff);
#endif // _DEBUG
} // namespace fms
