// xltest.h - Excel add-in test functions
#pragma once
#include "xll.h"
#include "uf8_to_mbcs.h"

namespace xll {

	inline int test_Num()
	{
		{
			XLOPER12 x = Num(1.23);
			XLOPER12 x2{ x };
			ensure(x == x2);
			x = x2;
			ensure(!(x != x2));

			ensure(xltype(x) == xltypeNum);
			ensure(x.val.num == 1.23);
			ensure(Num(x) == 1.23);
			Num(x) = 2.34;
			ensure(x.val.num == 2.34);
			ensure(Num(x) == 2.34);

			OPER o(2.34);
			ensure(xltype(o) == xltypeNum);
			ensure(Num(o) == 2.34);
			ensure(o == x);
			ensure(o.operator==(2.34));
			ensure(o == 2.34);
		}

		return TRUE;
	}
	inline int test_Str()
	{
		{	// const XCHAR*
			OPER s(L"str");
			ensure(xltype(s) == xltypeStr);
			OPER s2{ s };
			ensure(s2 == s);
			s = s2;
			ensure(!(s2 != s));
			ensure(Str(s) == L"str");
			ensure(s == L"str");
			ensure(!(s != "str"));
		}
		{	// const CHAR*
			OPER s("str");
			ensure(xltype(s) == xltypeStr);
			ensure(Str(s) == L"str");
			ensure(s == "str");
			ensure(!(s != L"str"));
		}

		return TRUE;
	}
	inline int test_Bool()
	{
		{	// Bool(bool)
			XLOPER12 x = Bool(true);
			XLOPER12 x2{ x };
			ensure(x == x2);
			x = x2;
			ensure(!(x != x2));

			ensure(xltype(x) == xltypeBool);
			ensure(Bool(x) == true);
			ensure(x.val.xbool == 1);	
			ensure(xltype(x) == xltypeBool);
			ensure(Bool(x) == true);
			ensure(x.val.xbool == 1);
		}
		{
			OPER x(false);
			ensure(xltype(x) == xltypeBool);
			ensure(Bool(x) == false);
			ensure(x.val.xbool == 0);
		}

		return TRUE;
	}
	inline int test_SRef()
	{
		{	// XLREF12
			XLREF12 ref{ 1, 2, 3, 4 };
			ensure(rows(ref) == 2);
			ensure(columns(ref) == 2);
			SRef xref(1, 3, 2, 2);
			ensure(xref == ref);
			SRef xref2{ ref };
			ensure(xref2 == ref);
			xref = xref2;
			ensure(!(xref != xref2));

			xref.translate(1, 2);
			ensure(xref == SRef(2, 5, 2, 2));
		}
		return TRUE;
	}
	inline int test_Multi()
	{
		{
			OPER m = Multi(Nil);
			ensure(rows(m) == 1 && columns(m) == 1);
			ensure(m[0] == Nil);
			ensure(m(0, 0) == Nil);
			ensure(m == m);
			ensure(!(m != m));
		}
		{
			OPER m = Multi(1, 2, 3);
			ensure(rows(m) == 1 && columns(m) == 3);
			ensure(m(0, 0) == 1);
			ensure(m(0, 1) == 2);
			ensure(m(0, 2) == 3);
		}
		{
			OPER m = Multi(1.23, "str", true, 4);
			ensure(rows(m) == 1 && columns(m) == 4);
			ensure(m(0, 0) == 1.23);
			ensure(m(0, 1) == L"str");
			ensure(m(0, 2) == true);
			ensure(m(0, 3) == 4);
			m.reshape(2, 2);
			ensure(rows(m) == 2 && columns(m) == 2);
			ensure(m(0, 0) == 1.23);
			ensure(m(0, 1) == L"str");
			ensure(m(1, 0) == true);
			ensure(m(1, 1) == 4);

			m.resize(2, 3);
			ensure(rows(m) == 2 && columns(m) == 3);
			ensure(m(0, 0) == 1.23);
			ensure(m(0, 1) == L"str");
			ensure(m(1, 0) == true);
			ensure(m(1, 1) == 4);
			ensure(m(0, 2) == Nil);
			ensure(m(1, 2) == Nil);

		}
		{
			OPER m(1, 1);
			ensure(rows(m) == 1 && columns(m) == 1);
			ensure(m[0] == Nil);
			ensure(m(0, 0) == Nil);
			m[0] = m;
			ensure(rows(m) == 1 && columns(m) == 1);
			ensure(m[0][0] == Nil);
			ensure(m[0](0, 0) == Nil);
			ensure(m(0, 0)[0] == Nil);
			ensure(m(0, 0)(0, 0) == Nil);
			//m(0, 0) = m;
			//ensure(m(0, 0) == Nil);
			//ensure(m[0][0] == Nil);
		}
		{
			OPER o;
			o.stack(Num(1.23));
			ensure(rows(o) == 1 && columns(o) == 1);
			ensure(o[0] == Num(1.23));
		}
		{
			OPER o(true);
			o.stack(Num(1.23));
			ensure(rows(o) == 1 && columns(o) == 2);
			ensure(o[0] == true);
			ensure(o[1] == Num(1.23));
		}
		{
			OPER o = Multi(Num(1.23), "str");
			ensure(rows(o) == 1 && columns(o) == 2);
			ensure(o[0] == Num(1.23));
			ensure(o[1] == L"str");

			o.stack(OPER(true));
			ensure(rows(o) == 1 && columns(o) == 3);
			ensure(o[0] == Num(1.23));
			ensure(o[1] == L"str");
			ensure(o[2] == true);

			o.reshape(rows(o), 1);
			o.stack(ErrValue);
			ensure(rows(o) == 4 && columns(o) == 1);
			ensure(o[0] == Num(1.23));
			ensure(o[1] == L"str");
			ensure(o[2] == true);
			ensure(o[3] == ErrValue);

			o.reshape(2, 2);
			o.stack(o);
			ensure(rows(o) == 4 && columns(o) == 2);
			ensure(o(0, 0) == Num(1.23));
			ensure(o(0, 1) == L"str");
			ensure(o(1, 0) == true);
			ensure(o(1, 1) == ErrValue);
			ensure(o(2, 0) == Num(1.23));
			ensure(o(2, 1) == L"str");
			ensure(o(3, 0) == true);
			ensure(o(3, 1) == ErrValue);
		}

		return TRUE;
	}
	inline int test_OPER_storage()
	{
		static_assert(sizeof(OPER) == sizeof(XLOPER12));
		OPER original = Multi(1.23, "hello", true, 4);
		auto* raw = original.val.array.lparray;
		ensure(xltype(raw[0]) == xltypeNum && raw[0].val.num == 1.23);
		ensure(xltype(raw[1]) == xltypeStr && raw[1] == L"hello");
		ensure(xltype(raw[2]) == xltypeBool && Bool(raw[2]));
		ensure(xltype(raw[3]) == xltypeInt && raw[3].val.w == 4);

		OPER copied(original);
		original[1] = "changed";
		ensure(copied[1] == "hello");
		ensure(copied.val.array.lparray != raw);
		ensure(copied.val.array.lparray[1].val.str != raw[1].val.str);
		copied[0] = copied[3];
		ensure(copied[0] == 4);
		copied = copied[1];
		ensure(copied == "hello");

		OPER inner = Multi(7, "nested");
		OPER outer(1, 1);
		outer[0] = inner;
		OPER nested_copy(outer);
		inner[1] = "other";
		const auto& nested = nested_copy.val.array.lparray[0];
		ensure(xltype(nested) == xltypeMulti);
		ensure(nested.val.array.lparray[0].val.w == 7);
		ensure(Str(nested.val.array.lparray[1]) == L"nested");
		outer[0][1] = "changed";
		ensure(outer[0][1] == "changed");
		ensure(nested_copy[0][1] == "nested");
		outer[0][0] = outer[0][1];
		ensure(outer[0][0] == "changed");
		const OPER& const_outer = outer;
		ensure(const_outer[0][0] == "changed");
		const auto nested_ref = outer[0];
		ensure(nested_ref[1] == "changed");
		OPER moved(std::move(nested_copy));
		ensure(nested_copy == Nil);
		ensure(xltype(moved.val.array.lparray[0]) == xltypeMulti);

		OPER empty(0, 3);
		OPER empty_copy(empty);
		ensure(empty == empty_copy);
		ensure(rows(empty_copy) == 0 && columns(empty_copy) == 3);
		OPER zero_columns(2, 0);
		ensure(xltype(zero_columns.row(1)) == xltypeMulti);
		ensure(xltype(zero_columns.row(-1)) == xltypeErr);

		XLOPER12 source[] = { Num(3.5), Bool(false), Int(9) };
		XLOPER12 external{ .val{ .array = { source, 1, 3 } }, .xltype = xltypeMulti | xlbitXLFree };
		OPER from_external(external);
		source[0] = Num(6.5);
		ensure(from_external.val.array.lparray[0].val.num == 3.5);
		ensure(from_external.val.array.lparray[2].val.w == 9);
		ensure(from_external.xltype == xltypeMulti);

		XCHAR word[] = { 2, L'o', L'k' };
		XLOPER12 partial[] = { XLOPER12{ .val{ .str = word }, .xltype = xltypeStr }, XLOPER12{ .xltype = xltypeRef } };
		XLOPER12 unsupported{ .val{ .array = { partial, 1, 2 } }, .xltype = xltypeMulti };
		bool copy_failed = false;
		try {
			copied = unsupported;
		}
		catch (const std::invalid_argument&) {
			copy_failed = true;
		}
		ensure(copy_failed && copied == "hello");

		const XCHAR text1[] = { L'a', 0, L'b' };
		const XCHAR text2[] = { L'a', 0, L'c' };
		OPER a{ std::basic_string_view<XCHAR>(text1, 3) };
		OPER b{ std::basic_string_view<XCHAR>(text2, 3) };
		ensure(a != b);

		bool rejected = false;
		try {
			OPER invalid(-1, 2);
		}
		catch (const std::exception&) {
			rejected = true;
		}
		ensure(rejected);
		return TRUE;
	}

	inline int test_Int()
	{
		{	// Int(int)
			XLOPER12 x = Int(123);
			ensure(xltype(x) == xltypeInt);
			ensure(x.val.w == 123);
		}
		{
			OPER x(456);
			ensure(xltype(x) == xltypeInt);
			ensure(x.val.w == 456);
			ensure(x == 456);
			ensure(!(x != 456));
		}
		return TRUE;
	}
	inline int test_OPER()
	{
		{	// default constructor
			OPER o;
			ensure(o == Nil);
			ensure(o != Missing);
			OPER o2{ o };
			ensure(o2 == o);
			o = o2;
			ensure(!(o2 != o));
		}
		{
			OPER m(1, 1);
			ensure(rows(m) == 1 && columns(m) == 1);
			ensure(m[0] == Nil);
			ensure(m(0, 0) == Nil);
			ensure(m == m);
			ensure(!(m != m));
			OPER m2{ m };
			ensure(m2 == m);
			m = m2;
			ensure(!(m2 != m));
		}
		{
			OPER m = Multi(1.23, L"str", true, Missing);
			m.reshape(2, 2);
			ensure(rows(m) == 2 && columns(m) == 2);
			ensure(m(0, 0) == OPER(1.23));
			ensure(m(0, 1) == OPER(L"str"));
			ensure(m(1, 0) == OPER(true));
			ensure(m(1, 1) == OPER(Missing));
		}

		return TRUE;
	}

	inline int test_utf8_to_mbcs()
	{
		ensure(utf8_to_wchar("").empty());
		ensure(utf8_to_wchar("plain ASCII") == L"plain ASCII");
		ensure(utf8_to_wchar(std::string_view("A\0B", 3)) == std::wstring(L"A\0B", 3));
		ensure(utf8_to_wchar(std::string_view("abc", 2)) == L"ab");

		ensure(utf8_to_wchar("caf\xC3\xA9") == L"caf\u00E9");
		ensure(utf8_to_wchar("\xE2\x82\xAC") == L"\u20AC");
		ensure(utf8_to_wchar("\xE2\x80\x9Cquoted\xE2\x80\x9D") == L"\u201Cquoted\u201D");
		ensure(utf8_to_wchar("\xF0\x9F\x98\x80") == std::wstring({ wchar_t(0xD83D), wchar_t(0xDE00) }));

		bool invalid_utf8 = false;
		try {
			utf8_to_wchar("A\xC3");
		}
		catch (const std::system_error&) {
			invalid_utf8 = true;
		}
		ensure(invalid_utf8);

		bool malformed_utf8 = false;
		try {
			utf8_to_wchar("A\xE2\x28\xA1");
		}
		catch (const std::system_error&) {
			malformed_utf8 = true;
		}
		ensure(malformed_utf8);

		return TRUE;
	}

	inline int test_All()
	{
		try {
			test_Num();
			test_Str();
			test_Bool();
			test_SRef();
			test_Multi();
			test_Int();
			test_OPER();
			test_OPER_storage();
			test_utf8_to_mbcs();
		}
		catch (const std::exception& ex) {
			XLL_ERROR(ex.what());
			return FALSE;
		}
		catch (...) {
			XLL_ERROR(__FUNCTION__ ": unknown exception");
			return FALSE;
		}

		return TRUE;
	}
} // namespace xll
