// fms_json.h - JSON serialization and deserialization
// https://www.json.org/json-en.html
#pragma once
#include <cassert>
#ifndef ensure
#define ensure assert
#define FMS_JSON_DEFINED_ENSURE
#endif
#include <map>
#include <memory>
#include <string>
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

	class Value;

	using Array = std::vector<Value>;
	using Member = std::pair<std::u8string, Value>;
	using Object = std::map<std::u8string, std::unique_ptr<Value>>;

	class Value {
		std::variant<std::monostate, bool, double, std::u8string, Array, Object> value;
		using Storage = std::variant<
			std::monostate, bool, double, std::u8string, Array, Object>;
	public:
		Value() : value() {}
		explicit Value(bool b) : value(b) {}
		explicit Value(double d) : value(d) {}
		explicit Value(const std::u8string& s) : value(s) {}
		explicit Value(const std::string& s) : value(std::u8string{ s.begin(), s.end() }) {}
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
			: value(std::visit([](const auto& item) -> Storage {
			using T = std::decay_t<decltype(item)>;

			if constexpr (std::is_same_v<T, Object>) {
				Object copy;
				for (const auto& [key, ptr] : item) {
					copy.emplace(key, ptr ? std::make_unique<Value>(*ptr) : nullptr);
				}
				return Storage(std::in_place_type<Object>, std::move(copy));
			}
			else {
				return Storage(std::in_place_type<T>, item);
			}
				}, other.value))
		{}
		Value& operator=(const Value& other) = delete;
		Value(Value&& other) = default;
		Value& operator=(Value&& other) = default;
		~Value() = default;

		bool operator==(const Value&) const = default;

		Type type() const
		{
			if (std::holds_alternative<std::monostate>(value)) return Type::Null;
			if (std::holds_alternative<bool>(value)) return Type::Bool;
			if (std::holds_alternative<double>(value)) return Type::Number;
			if (std::holds_alternative<std::u8string>(value)) return Type::String;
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
		const std::u8string& String() const
		{
			return std::get<std::u8string>(value);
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
		const Value& operator[](const std::u8string& key) const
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
		ensure(v2.type() == Type::Bool);
		ensure(v2.Boolean() == true);

		Value v3(3.14);
		ensure(v3.type() == Type::Number);
		ensure(v3.Number() == 3.14);

		Value v4(std::u8string{ u8"Hello, World!" });
		ensure(v4.type() == Type::String);
		ensure(v4.String() == u8"Hello, World!");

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

		Array scores;
		scores.emplace_back(95.0);
		scores.emplace_back(98.0);
		Object person;
		person.emplace(u8"name", std::make_unique<Value>(std::u8string{ u8"Ada" }));
		person.emplace(u8"active", std::make_unique<Value>(true));
		person.emplace(u8"scores", std::make_unique<Value>(std::move(scores)));
		Value v6(std::move(person));
		ensure(v6.type() == Type::Object);
		ensure(v6[u8"name"].String() == u8"Ada");
		ensure(v6[u8"active"].Boolean() == true);
		ensure(v6[u8"scores"].Array_().size() == 2);
		ensure(v6[u8"scores"][0].Number() == 95.0);
		ensure(v6[u8"scores"][1].Number() == 98.0);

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