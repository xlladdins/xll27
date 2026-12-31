// fms_json.h - JSON serialization and deserialization
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.

// https://www.json.org/json-en.html
#pragma once
#include <cassert>
#ifndef ensure
#define ensure assert
#define FMS_JSON_DEFINED_ENSURE
#endif
#include <charconv>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace fms::json {

	// value: object|array|string|number|"true"|"false"|"null"
	enum class Type {
		Object,
		Array,
		String,
		Number,
		Boolean,
		Null
	};

	using Null = std::monostate;
	using Boolean = bool;
	using Number = double;

	// A JSON string is UTF-8 encoded.
	class String {
		std::u8string s;
	public:
		String() : s() {}
		String(const std::u8string& s) : s(s) {}
		String(const std::string& s) : s(std::u8string{ s.begin(), s.end() }) {}
		String(const char* s) : s(std::u8string{ s, s + std::strlen(s) }) {}
		String(const char8_t* s) : s(std::u8string{ s, s + std::strlen(reinterpret_cast<const char*>(s)) }) {}
		template<std::size_t N>
		String(const char8_t(&s)[N]) : s(std::u8string{ s, s + N - 1 }) {}
		template<std::size_t N>
		String(const char(&s)[N]) : s(std::u8string{ s, s + N - 1 }) {}
		String(const String&) = default;

		String(String&&) = default;
		String& operator=(const String&) = default;
		String& operator=(String&&) = default;
		~String() = default;

		auto operator<=>(const String&) const = default;

		const std::u8string& str() const
		{
			return s;
		}
	};

	class Value;

	using Array = std::vector<Value>;
	using Member = std::pair<String, Value>;
	// Allow nested objects using shared_ptr to avoid recursive type definition.
	using Object = std::map<String, std::shared_ptr<Value>>;

	class Value {
		std::variant<Object,Array,String,Number,Boolean,Null> value;

		// Clone a Value by creating a deep copy of its contents.
		static decltype(value) clone(const decltype(value)& source)
		{
			return std::visit([](const auto& item) -> decltype(value) {
				using T = std::decay_t<decltype(item)>;
				if constexpr (std::is_same_v<T, Object>) {
					Object copy;
					for (const auto& [k, v] : item) {
						copy.emplace(k, std::make_shared<Value>(*v));
					}
					return copy;
				}
				else {
					return item;
				}
			}, source);
		}

	public:
		Value() : value() {} // default to Null/std::monostate
		explicit Value(Boolean b) : value(b) {}
		explicit Value(Number d) : value(d) {}
		explicit Value(String s) : value(std::move(s)) {}
		explicit Value(Array a) : value(std::move(a)) {}
		//Value(std::initializer_list<Value> il) : value(Array{ il }) {}
		explicit Value(Object o) : value(std::move(o)) {}
		/*
		Value(std::initializer_list<Member> il) : value(Object{})
		{
			auto& obj = std::get<Object>(value);
			for (auto& [k, v] : il) {
				obj.emplace(k, std::make_unique<Value>(std::move(v)));
			}
		}
		*/

		Value(const Value& other)
			: value(clone(other.value))
		{}
		Value& operator=(const Value& other)
		{
			if (this != &other) {
				Value tmp(other);
				std::swap(value, tmp.value);
			}
			return *this;
		}
		Value(Value&& other) = default;
		Value& operator=(Value&& other) = default;
		~Value() = default;

		friend void swap(Value& a, Value& b) noexcept
		{
			std::swap(a.value, b.value);
		}

		bool operator==(const Value& other) const
		{
			if (type() != other.type()) {
				return false;
			}

			switch (type()) {
			case Type::Null:
				return true;
			case Type::Boolean:
				return Boolean() == other.Boolean();
			case Type::Number:
				return Number() == other.Number();
			case Type::String:
				return String_() == other.String_();
			case Type::Array:
				return Array_() == other.Array_();
			case Type::Object: 
			{
				const Object& lhs = Object_();
				const Object& rhs = other.Object_();
				if (lhs.size() != rhs.size()) {
					return false;
				}
				for (const auto& [key, val] : lhs) {
					auto iter = rhs.find(key);
					if (iter == rhs.end() || !(*val == *iter->second)) {
						return false;
					}
				}
				return true;
			}
			default:
				return false;
			}
		}

		Type type() const
		{
			if (std::holds_alternative<std::monostate>(value)) return Type::Null;
			if (std::holds_alternative<bool>(value)) return Type::Boolean;
			if (std::holds_alternative<double>(value)) return Type::Number;
			if (std::holds_alternative<String>(value)) return Type::String;
			if (std::holds_alternative<Array>(value)) return Type::Array;
			if (std::holds_alternative<Object>(value)) return Type::Object;

			throw std::bad_variant_access();
		}

		void Null()
		{
			ensure(std::holds_alternative<std::monostate>(value));
		}
		bool Boolean() const
		{
			return std::get<bool>(value);
		}
		Number Number() const
		{
			return std::get<double>(value);
		}
		const String& String_() const
		{
			return std::get<String>(value);
		}
		const Array& Array_() const
		{
			return std::get<Array>(value);
		}
		const Value& operator[](size_t index) const
		{
			return std::get<Array>(value)[index];
		}
		const Object& Object_() const
		{
			return std::get<Object>(value);
		}
		const Value& operator[](const String& key) const
		{
			return *std::get<Object>(value).at(key);
		}
	};

	inline int Value_test()
	{
		{
			Value v;
			Value v_{ v };
			ensure(v_ == v);
			v = v_;
			ensure(!(v_ != v));

			ensure(v.type() == Type::Null);
			v.Null();
		}
		{
			Value v(true);
			Value v_(v);
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));
			ensure(v.type() == Type::Boolean);
			ensure(v.Boolean() == true);
		}
		{
			Value v(false);
			Value v_{ v };
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));	

			ensure(v.type() == Type::Boolean);
			ensure(v.Boolean() == false);
		}
		{
			Value v(3.14);
			Value v_{ v };
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));

			ensure(v.type() == Type::Number);
			ensure(v.Number() == 3.14);
		}
		{
			Value v(String{ u8"Hello, World!" });
			Value v_(v);
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));
	
			ensure(v.type() == Type::String);
			ensure(v.String_() == u8"Hello, World!");
		}
		{
			Value v(String{ "Hello, World!" });
			Value v_(v);
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));

			ensure(v.type() == Type::String);
			ensure(v.String_() == "Hello, World!");
		}
		{
			Array values;
			values.emplace_back(1.0);
			values.emplace_back(2.0);
			values.emplace_back(3.0);
			Value v(std::move(values));
			Value v_(v);
			ensure(v_ == v);
			v = v_;

			ensure(!(v != v_));
			ensure(v.type() == Type::Array);
			ensure(v.Array_().size() == 3);
			ensure(v[0].Number() == 1.0);
			ensure(v[1].Number() == 2.0);
			ensure(v[2].Number() == 3.0);
			}
		{
			Array scores;
			scores.emplace_back(95.0);
			scores.emplace_back(98.0);
			Object person;
			person.emplace(u8"name", std::make_unique<Value>(String{ u8"Ada" }));
			person.emplace(u8"active", std::make_unique<Value>(true));
			person.emplace(u8"scores", std::make_unique<Value>(std::move(scores)));
			Value v(std::move(person));
			ensure(v.type() == Type::Object);
			ensure(v[u8"name"].String_() == u8"Ada");
			ensure(v[u8"active"].Boolean() == true);
			ensure(v[u8"scores"].Array_().size() == 2);
			ensure(v[u8"scores"][0].Number() == 95.0);
			ensure(v[u8"scores"][1].Number() == 98.0);
			Value v_(v);
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));

			Value v1(std::move(v));
			Value v1_(v1);
			ensure(v1_ == v1);
			v1 = v1_;
			ensure(!(v1 != v1_));

			ensure(v1.type() == Type::Object);
			ensure(v1[u8"name"].String_() == u8"Ada");
			ensure(v1[u8"active"].Boolean() == true);
			ensure(v1[u8"scores"].Array_().size() == 2);
			ensure(v1[u8"scores"][0].Number() == 95.0);
			ensure(v1[u8"scores"][1].Number() == 98.0);
		}
		{
			Value v(Object({ { u8"key1", std::make_unique<Value>(1.0) },{ u8"key2", std::make_unique<Value>(2.0) } }));
			Value v_(v);
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));

			ensure(v.type() == Type::Object);
			ensure(v[u8"key1"].Number() == 1.0);
			ensure(v[u8"key2"].Number() == 2.0);
		}
		{
			std::u8string json = u8R"({"name":"Alice","age":30,"isStudent":false,"scores":[95,98,87],"address":{"street":"123 Main St","city":"Anytown"}})";
			Value v(Object({
				{ u8"name", std::make_unique<Value>(String{ u8"Alice" }) },
				{ u8"age", std::make_unique<Value>(30.0) },
				{ u8"isStudent", std::make_unique<Value>(false) },
				{ u8"scores", std::make_unique<Value>(Array{ Value(95.0), Value(98.0), Value(87.0) }) },
				{ u8"address", std::make_unique<Value>(Object({
					{ u8"street", std::make_unique<Value>(String{ u8"123 Main St" }) },
					{ u8"city", std::make_unique<Value>(String{ u8"Anytown" }) }
					})) }
				}));
			ensure(v.type() == Type::Object);
			ensure(v[u8"name"].String_() == u8"Alice");
			ensure(v[u8"age"].Number() == 30.0);
			ensure(v[u8"isStudent"].Boolean() == false);
			ensure(v[u8"scores"].Array_().size() == 3);
			ensure(v[u8"scores"][0].Number() == 95.0);
			ensure(v[u8"scores"][1].Number() == 98.0);
			ensure(v[u8"scores"][2].Number() == 87.0);
			ensure(v[u8"address"].type() == Type::Object);
			ensure(v[u8"address"][u8"street"].String_() == u8"123 Main St");
			ensure(v[u8"address"][u8"city"].String_() == u8"Anytown");
		}

		return 0;
	}

	// Contiguous array  of UTF-8 characters. The length is negative if there is a parse error.
	// Parsing modifies the view to point to the next character after the parsed value.
	class view {
		char8_t* v;
		int len;
	public:
		constexpr view() 
			: v(nullptr), len(0) 
		{}
		// null terminated string.
		constexpr view(const char8_t* v) 
			: v(const_cast<char8_t*>(v)), len(static_cast<int>(std::strlen(reinterpret_cast<const char*>(v))) ) 
		{}
		constexpr view(std::string_view sv) 
			: v(const_cast<char8_t*>(reinterpret_cast<const char8_t*>(sv.data()))), len(static_cast<int>(sv.size())) 
		{}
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
		// Works right with error messages.
		constexpr std::basic_string_view<char8_t> str() const
		{
			return std::basic_string_view<char8_t>(v, std::abs(len));
		}

		// increment by one UTF-8 codepoint
		constexpr view& operator++()
		{
			if (len >= 1 &&	*v < 0x80) {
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
		constexpr view& eat_any(const char8_t* str)
		{
			if (len > 0 && view(str).str().contains(*v)) {
				++(*this);
			}
			else {
				error();
			}
			return *this;
		}
		// Eat initial whitespace characters: space, tab, newline, carriage return.
		constexpr view& trim()
		{
			return eat_any(u8" \t\n\r");
		}

		Value parse_null()
		{
			if (eat(u8"null").ok()) {
				return Value();
			}
			else {
				error();
				return Value();
			}	
		}

		// object
		//	'{' ws '}'
		//	'{' members '}'
		// array
		//	'[' ws ']'
		// 	'[' elements ']'
		// string
		//	'"' characters '"'
		/*
		template<class Object, class T = char>
		constexpr Value parse(view v)
		{
			switch (*v) {
				case '{':
					return parse_object(v); // error if not closed by '}'
				case '[':
					return parse_array(v); // error if not closed by ']'
				case '"':
					return parse_string(v); // error if not closed by '"'
				case optional sign followed by digit:
					return parse_number(v);
				case 't':
					return parse_true(v);
				case 'f':
					return parse_false(v);
				case 'n':
					return parse_null(v);
				default:
					return error();
			}
			v.eat('{');
			if (!v.ok()) {
				return Object{v.error()};
			}
			v.eat_ws();

			return parse_members(v);
		}
		*/

	};

	inline Number parse_number(view& v)
	{
		// TODO: Implement proper number parsing using std::from_chars.
		Number result = std::numeric_limits<double>::quiet_NaN();

		const char* b = reinterpret_cast<const char*>(v.begin());
		const char* e = reinterpret_cast<const char*>(v.end());
		auto [ptr, ec] = std::from_chars(b, e, result);
		if (ec == std::errc()) {
			v += static_cast<int>(ptr - b);
		}
		else {
			v.error();
		}
		v.trim();

		return result;
	}
	inline Object parse_object(view& /*v*/)
	{
		Object object;
		/*v.eat_all(view(u8"{"));
		if (!v.ok()) {
			return obj;
		}
		v.eat_ws();
		// parse_member(v)
		if (v.ok() && *v == u8'}') {
			++v;
			return obj;
		}
		while (v.ok()) {
			v.eat_ws();
			String key;
			if (*v == u8'"') {
		*/
		return object;
	}


} // namespace fms
#ifdef FMS_JSON_DEFINED_ENSURE
#undef ensure
#undef FMS_JSON_DEFINED_ENSURE
#endif