// fms_json.h - JSON serialization and deserialization
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.
// https://www.json.org/json-en.html
#pragma once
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
#include "fms_error.h"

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
	using String = std::string;

	class Value;

	using Array = std::vector<Value>;
	using Member = std::pair<String, Value>;
	// Allow nested objects using shared_ptr to avoid recursive type definition.
	using Object = std::map<String, std::shared_ptr<Value>>;

	class Value {
		std::variant<Object, Array, String, Number, Boolean, Null> value;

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
		Value() : value(std::monostate{}) {} // default to Null/std::monostate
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

		bool Null()
		{
			return std::holds_alternative<std::monostate>(value);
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
			person.emplace("name", std::make_unique<Value>(String{ "Ada" }));
			person.emplace("active", std::make_unique<Value>(true));
			person.emplace("scores", std::make_unique<Value>(std::move(scores)));
			Value v(std::move(person));
			ensure(v.type() == Type::Object);
			ensure(v["name"].String_() == "Ada");
			ensure(v["active"].Boolean() == true);
			ensure(v["scores"].Array_().size() == 2);
			ensure(v["scores"][0].Number() == 95.0);
			ensure(v["scores"][1].Number() == 98.0);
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
			ensure(v1["name"].String_() == "Ada");
			ensure(v1["active"].Boolean() == true);
			ensure(v1["scores"].Array_().size() == 2);
			ensure(v1["scores"][0].Number() == 95.0);
			ensure(v1["scores"][1].Number() == 98.0);
		}
		{
			Value v(Object({ { "key1", std::make_unique<Value>(1.0) },{ "key2", std::make_unique<Value>(2.0) } }));
			Value v_(v);
			ensure(v_ == v);
			v = v_;
			ensure(!(v != v_));

			ensure(v.type() == Type::Object);
			ensure(v["key1"].Number() == 1.0);
			ensure(v["key2"].Number() == 2.0);
		}
		{
			std::string json = R"({"name":"Alice","age":30,"isStudent":false,"scores":[95,98,87],"address":{"street":"123 Main St","city":"Anytown"}})";
			Value v(Object({
				{ "name", std::make_unique<Value>(String{ "Alice" }) },
				{ "age", std::make_unique<Value>(30.0) },
				{ "isStudent", std::make_unique<Value>(false) },
				{ "scores", std::make_unique<Value>(Array{ Value(95.0), Value(98.0), Value(87.0) }) },
				{ "address", std::make_unique<Value>(Object({
					{ "street", std::make_unique<Value>(String{ "123 Main St" }) },
					{ "city", std::make_unique<Value>(String{ "Anytown" }) }
					})) }
				}));
			ensure(v.type() == Type::Object);
			ensure(v["name"].String_() == "Alice");
			ensure(v["age"].Number() == 30.0);
			ensure(v["isStudent"].Boolean() == false);
			ensure(v["scores"].Array_().size() == 3);
			ensure(v["scores"][0].Number() == 95.0);
			ensure(v["scores"][1].Number() == 98.0);
			ensure(v["scores"][2].Number() == 87.0);
			ensure(v["address"].type() == Type::Object);
			ensure(v["address"]["street"].String_() == "123 Main St");
			ensure(v["address"]["city"].String_() == "Anytown");
		}

		return 0;
	}

	inline Number _Number(view& v) noexcept
	{
		Number result = std::numeric_limits<double>::quiet_NaN();

		const char* b = reinterpret_cast<const char*>(std::to_address(v.begin()));
		const char* e = reinterpret_cast<const char*>(std::to_address(v.end()));
		auto [p, ec] = std::from_chars(b, e, result);
		if (ec == std::errc()) {
			v += static_cast<int>(p - b);
		}
		else {
			v.error();
		}

		return result;
	}
	// string: '"' characters '"'
	inline String _String(view& v)
	{
		String result;

		auto append_codepoint = [&](unsigned int codepoint) {
			if (codepoint <= 0x7F) {
				result.push_back(static_cast<char>(codepoint));
			}
			else if (codepoint <= 0x7FF) {
				result.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
				result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
			}
			else if (codepoint <= 0xFFFF) {
				result.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
				result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
				result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
			}
			else {
				result.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
				result.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
				result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
				result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
			}
		};

		ensure(v.eat("\""));
		while (v.ok()) {
			if (*v == '"') {
				++v;
				return result;
			}
			if (*v == '\\') {
				++v;
				ensure(v.ok());
				if (*v == '\\') {
					++v; result.push_back('\\');
				}
				else if (*v == '"') {
					++v;  result.push_back('"');
				}
				else if (*v == '/') {
					++v; result.push_back('/');
				}
				else if (*v == 'b') {
					++v; result.push_back('\b');
				}
				else if (*v == 'f') {
					++v; result.push_back('\f');
				}
				else if (*v == 'n') {
					++v; result.push_back('\n');
				}
				else if (*v == 'r') {
					++v; result.push_back('\r');
				}
				else if (*v == 't') {
					++v; result.push_back('\t');
				}
				else if (*v == 'u') {
					++v;
					unsigned int cp = v.read_hex4();
					ensure(v);
					append_codepoint(cp);
					break;
				}
				else {
					v.error();
				}
			}
			else {
				result.push_back(*v++);
			}
		}
		return result;
	}

	Value _Value(view& v);

	// element: ws value ws
	inline Value _Element(view& v)
	{
		v.trim();
		Value value = _Value(v);
		ensure(v);
		v.trim();
		return value;
	}

	// array: '[' ws ']' | '[' elements ']'
	// elements: element | element ',' elements
	inline Array _Array(view& v)
	{
		Array array;

		ensure(v.eat("["));
		v.trim();
		if (*v == ']') {
			++v;
			return array;
		}
		while (v) {
			array.emplace_back(_Element(v));
			ensure(v);
			if (*v == ']') {
				++v;
				break;
			}
			ensure(v.eat(","));
		}

		return array;
	}

	// member: ws string ws ':' element
	// element: ws value ws
	inline Member _Member(view& v)
	{
		String key;
		Value value;

		v.trim();
		key = _String(v);
		ensure(v);
		v.trim();
		ensure(v.eat(":"));
		value = _Element(v);
		ensure(v);

		return Member{ std::move(key), std::move(value) };
	}

	// object: '{' ws '}' | '{' members '}'
	inline Object _Object(view& v)
	{
		Object object;

		ensure(v.eat("{"));
		v.trim();

		if (*v == '}') {
			++v;
			return object;
		}

		while (v) {
			const auto [key, val] = _Member(v);
			ensure(v);
			object[key] = std::make_shared<Value>(std::move(val));

			v.trim();
			if (*v == '}') {
				++v;
				break;
			}
			ensure(*v == ',');
			++v;
			v.trim();
			ensure(v && *v != '}');
		}

		return object;
	}

	// value: object | array | string | number | "true" | "false" | "null"
	Value _Value(view& v)
	{
		static const std::string_view digits = "0123456789";

		v.trim();

		if (*v == '{') {
			return Value(_Object(v));
		}
		if (*v == '[') {
			return Value(_Array(v));
		}
		if (*v == '"') {
			return Value(_String(v));
		}
		if (*v == '-' || digits.contains(*v)) {
			return Value(_Number(v));
		}
		if (v.starts_with("null")) {
			v.eat("null");
			return Value();
		}
		if (v.starts_with("false")) {
			v.eat("false");
			return Value(false);
		}
		if (v.starts_with("true")) {
			v.eat("true");
			return Value(true);
		}
		ensure(!v.error());
		return Value();
	}

#ifdef _DEBUG
	inline int test_Value()
	{
		{
			view input("null");
			Value v = _Value(input);
			ensure(v.type() == Type::Null);
		}
		{
			view input("true");
			Value v = _Value(input);
			ensure(v.type() == Type::Boolean);
			ensure(v.Boolean() == true);
		}
		{
			view input("false");
			Value v = _Value(input);
			ensure(v.type() == Type::Boolean);
			ensure(v.Boolean() == false);
		}
		{
			view input(R"([1,2,{"active":true},"hello\nworld"])");
			Value v = _Value(input);
			ensure(v.type() == Type::Array);
			ensure(v.Array_().size() == 4);
			ensure(v[0].Number() == 1.0);
			ensure(v[1].Number() == 2.0);
			ensure(v[2]["active"].Boolean() == true);
			ensure(v[3].String_() == "hello\nworld");
		}
		{
			view input(R"("quote: \" slash: \/ backslash: \\ \b \f\n\r\t \u00E9\uD83D\uDE00")");
			String value = _String(input);
			ensure(input == "quote: \" slash: / backslash: \\ \b \f\n\r\t \u00E9\U0001F600");
			ensure(input.size() == 0);
		}
		{
			view input(R"("\q")");
			_String(input);
			ensure(!input.ok());
		}
		return 0;
	}
#endif // _DEBUG

} // namespace fms
#ifdef FMS_JSON_DEFINED_ENSURE
#undef ensure
#undef FMS_JSON_DEFINED_ENSURE
#endif