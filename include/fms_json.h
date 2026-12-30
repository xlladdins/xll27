// fms_json.h - JSON serialization and deserialization
// https://www.json.org/json-en.html
#pragma once
#include <cassert>
#ifndef ensure
#define ensure assert
#define FMS_JSON_DEFINED_ENSURE
#endif
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace fms::json {

	enum class Type {
		Null,
		Bool,
		Number,
		String,
		Array,
		Object
	};

	// JSON string is UTF-8 encoded. Use String to hold the string.
	class String {
		std::u8string s;
	public:
		String() : s() {}
		String(const std::u8string& s) : s(s) {}
		String(const std::string& s) : s(std::u8string{ s.begin(), s.end() }) {}
		String(const char* s) : s(std::u8string{ s, s + strlen(s) }) {}
		String(const char8_t* s) : s(std::u8string{ s, s + strlen(reinterpret_cast<const char*>(s)) }) {}
		template<std::size_t N>
		String(const char8_t(&s)[N]) : s(std::u8string{s, s + N - 1}) {}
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
	using Object = std::map<String, std::shared_ptr<Value>>;

	class Value {
		std::variant<std::monostate, bool, double, String, Array, Object> value;
		// Create new unique_ptr<Value> for each member of o.
		static Object copy(const Object& o)
		{
			Object copy;
			for (const auto& [k, v] : o) {
				copy.emplace(k, std::make_shared<Value>(*v));
			}
			return copy;
		}
	public:
		Value() : value() {}
		explicit Value(bool b) : value(b) {}
		explicit Value(double d) : value(d) {}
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
		using Variant = std::variant<std::monostate, bool, double, String, Array, Object>;

		static Variant copyVariant(const Variant& source)
		{
			return std::visit([](const auto& item) -> Variant {
				using T = std::decay_t<decltype(item)>;
				if constexpr (std::is_same_v<T, Object>) {
					return copy(item);
				}
				else {
					return item;
				}
			}, source);
		}

		Value(const Value& other)
			: value(copyVariant(other.value))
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
			case Type::Bool:
				return Boolean() == other.Boolean();
			case Type::Number:
				return Number() == other.Number();
			case Type::String:
				return String_() == other.String_();
			case Type::Array:
				return Array_() == other.Array_();
			case Type::Object: {
				const Object& lhs = Object_();
				const Object& rhs = other.Object_();
				if (lhs.size() != rhs.size()) {
					return false;
				}
				for (const auto& [key, val] : lhs) {
					auto found = rhs.find(key);
					if (found == rhs.end() || !(*val == *found->second)) {
						return false;
					}
				}
				return true;
			}
			}
			return false;
		}

		Type type() const
		{
			if (std::holds_alternative<std::monostate>(value)) return Type::Null;
			if (std::holds_alternative<bool>(value)) return Type::Bool;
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
		double Number() const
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
		Value v1;
		ensure(v1.type() == Type::Null);
		v1.Null();

		Value v2(true);
		Value v2_(v2);
		ensure(v2_ == v2);
		v2 = v2_;
		ensure(!(v2 != v2_));
		ensure(v2.type() == Type::Bool);
		ensure(v2.Boolean() == true);

		Value v3(3.14);
		ensure(v3.type() == Type::Number);
		ensure(v3.Number() == 3.14);

		Value v4(String{ u8"Hello, World!" });
		ensure(v4.type() == Type::String);
		ensure(v4.String_() == u8"Hello, World!");
		Value v4_(v4);
		ensure(v4_ == v4);
		v4 = v4_;
		ensure(!(v4 != v4_));

		Array values;
		values.emplace_back(1.0);
		values.emplace_back(2.0);
		values.emplace_back(3.0);
		Value v5(std::move(values));
		ensure(v5.type() == Type::Array);
		ensure(v5.Array_().size() == 3);
		ensure(v5[0].Number() == 1.0);
		ensure(v5[1].Number() == 2.0);
		ensure(v5[2].Number() == 3.0);
		Value v5_(v5);
		ensure(v5_ == v5);
		v5 = v5_;
		ensure(!(v5 != v5_));

		Array scores;
		scores.emplace_back(95.0);
		scores.emplace_back(98.0);
		Object person;
		person.emplace(u8"name", std::make_unique<Value>(String{ u8"Ada" }));
		person.emplace(u8"active", std::make_unique<Value>(true));
		person.emplace(u8"scores", std::make_unique<Value>(std::move(scores)));
		Value v6(std::move(person));
		ensure(v6.type() == Type::Object);
		ensure(v6[u8"name"].String_() == u8"Ada");
		ensure(v6[u8"active"].Boolean() == true);
		ensure(v6[u8"scores"].Array_().size() == 2);
		ensure(v6[u8"scores"][0].Number() == 95.0);
		ensure(v6[u8"scores"][1].Number() == 98.0);
		Value v6_(v6);
		ensure(v6_ == v6);
		v6 = v6_;
		ensure(!(v6 != v6_));

		Value v7(std::move(v6));
		ensure(v7.type() == Type::Object);
		ensure(v7[u8"name"].String_() == u8"Ada");
		ensure(v7[u8"active"].Boolean() == true);
		ensure(v7[u8"scores"].Array_().size() == 2);
		ensure(v7[u8"scores"][0].Number() == 95.0);
		ensure(v7[u8"scores"][1].Number() == 98.0);
		Value v7_(v7);
		ensure(v7_ == v7);
		v7 = v7_;
		ensure(!(v7 != v7_));

		Value v8(Object({ { u8"key1", std::make_unique<Value>(1.0) },{ u8"key2", std::make_unique<Value>(2.0) } }));
		ensure(v8.type() == Type::Object);
		ensure(v8[u8"key1"].Number() == 1.0);
		ensure(v8[u8"key2"].Number() == 2.0);
		Value v8_(v8);
		ensure(v8_ == v8);
		v8 = v8_;
		ensure(!(v8 != v8_));

		return 0;
	}

	class view {
		char8_t* v;
		int len;
	public:
		constexpr view(char8_t* v, int len) : v(v), len(len) {}
		template<size_t N>
		constexpr view(char8_t(&v)[N]) : v(v), len(N - 1) {}

		// Parse error is indicated by negative length.
		constexpr bool ok() const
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

		// Consume a character if it matches c. Otherwise set error.
		constexpr view& eat(char8_t c)
		{
			if (len > 0 && *v == c) {
				++v;
				--len;
			}
			else {
				error();
			}
			return *this;
		}
		constexpr view& eat_ws()
		{
			while (len > 0 && (*v == ' ' || *v == '\t' || *v == '\n' || *v == '\r')) {
				++v;
				--len;
			}
			return *this;
		}

		bool parse_null()
		{
			return len >= 4 && v[0] == 'n' && v[1] == 'u' && v[2] == 'l' && v[3] == 'l';
		}

		// object
		//	'{' ws '}'
		//	'{' members '}'
		/*
		template<class Object, class T = char>
		constexpr Object parse_object(view v)
		{
			v.eat('{');
			if (!v.ok()) {
				return Object{v.error()};
			}
			v.eat_ws();

			return parse_members(v);
		}
		*/

	};


} // namespace fms
#ifdef FMS_JSON_DEFINED_ENSURE
#undef ensure
#undef FMS_JSON_DEFINED_ENSURE
#endif