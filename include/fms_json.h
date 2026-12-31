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
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include "fms_view.h"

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

	inline Number _Number(view& v)
	{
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

		return result;
	}

	inline String _String(view& v)
	{
		static const std::basic_string_view<char8_t> hex = u8"0123456789abcdefABCDEF";
		static const std::basic_string_view<char8_t> control = u8"\"\\/\b\f\n\r\t";

		ensure(v.eat(u8"\"").ok());
		const char8_t* start = v.begin();
		while (v.ok() && *v != u8'"') {
			if (*v == u8'\\') {
				++v;
				if (control.contains(*v)) {
					++v;
				}
				else if (*v == u8'u') {
					++v;
					for (int i = 0; i < 4; ++i) {
						if (!hex.contains(*v)) {
							v.error();
							break;
						}
						++v;
					}
				}
			}
			++v;
		}
		const char8_t* end = v.begin();
		ensure(v.eat(u8"\"").ok());

		return String(std::u8string{ start, end });
	}

	Value _Value(view& v);

	inline Array _Array(view& v)
	{
		Array array;

		v.trim();
		if (*v == u8']') {
			++v;
			return array;
		}

		while (v.ok()) {
			array.emplace_back(_Value(v));
			ensure(v.ok());
			v.trim();
			if (*v == u8']') {
				++v;
				break;
			}
			ensure(*v == u8',');
			++v;
			v.trim();
			ensure(v.ok() && *v != u8']');
		}

		return array;
	}

	inline Member _Member(view& v)
	{
		String key;
		Value value;

		v.trim();
		key = _String(v);
		ensure(v.ok());
		v.trim();
		ensure(v.eat(u8":").ok());
		value = _Value(v);
		ensure(v.ok());

		return Member{ std::move(key), std::move(value) };
	}

	inline Object _Object(view& v)
	{
		Object object;

		v.trim();
		if (*v == u8'}') {
			++v;
			return object;
		}

		while (v.ok()) {
			const auto [key, val] = _Member(v);
			ensure(v.ok());
			object[key] = std::make_shared<Value>(std::move(val));

			v.trim();
			if (*v == u8'}') {
				++v;
				break;
			}
			ensure(*v == u8',');
			++v;
			v.trim();
			ensure(v.ok() && *v != u8'}');
		}

		return object;
	}

	Value _Value(view& v)
	{
		static const std::basic_string_view<char8_t> digits = u8"0123456789";

		v.trim();

		if (*v == u8'{') {
			++v;
			return Value(_Object(v));
		}
		if (*v == u8'[') {
			++v;
			return Value(_Array(v));
		}
		if (*v == u8'"') {
			return Value(_String(v));
		}

		view literal = v;
		if (literal.eat(u8"null").ok()) {
			v = literal;
			return Value();
		}
		literal = v;
		if (literal.eat(u8"false").ok()) {
			v = literal;
			return Value(false);
		}
		literal = v;
		if (literal.eat(u8"true").ok()) {
			v = literal;
			return Value(true);
		}
		if (*v == u8'-' || digits.contains(*v)) {
			return Value(_Number(v));
		}

		v.error();
		return Value();
	}

#ifdef _DEBUG
	inline int test_Value()
	{
		{
			view input(u8"null");
			Value v = _Value(input);
			ensure(v.type() == Type::Null);
		}
		{
			view input(u8"true");
			Value v = _Value(input);
			ensure(v.type() == Type::Boolean);
			ensure(v.Boolean() == true);
		}
		{
			view input(u8"false");
			Value v = _Value(input);
			ensure(v.type() == Type::Boolean);
			ensure(v.Boolean() == false);
		}
		{
			view input(u8R"([1,2,{"active":true},"hello\nworld"])");
			Value v = _Value(input);
			ensure(v.type() == Type::Array);
			ensure(v.Array_().size() == 4);
			ensure(v[0].Number() == 1.0);
			ensure(v[1].Number() == 2.0);
			ensure(v[2][u8"active"].Boolean() == true);
			ensure(v[3].String_().str() == u8"hello\nworld");
		}
		return 0;
	}
#endif // _DEBUG

} // namespace fms
#ifdef FMS_JSON_DEFINED_ENSURE
#undef ensure
#undef FMS_JSON_DEFINED_ENSURE
#endif