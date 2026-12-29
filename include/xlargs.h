// xlargs.h - Specify argument types for xlfRegister.
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.
#pragma once
#include "xlexcel.h"

namespace xll {

	// https://learn.microsoft.com/en-us/office/client-developer/excel/xlfregister-form-1#data-types
	// Argument types for Excel functions.
	// XLL_XXX, Excel4, Excel12, description
#define XLL_ARG_TYPE(X)                                                          \
	X(BOOL,     "A", "A",  "short int used as logical")                          \
	X(DOUBLE,   "B", "B",  "double")                                             \
	X(CSTRING,  "C", "C%", "XCHAR* to C style NULL terminated unicode string")   \
	X(PSTRING,  "D", "D%", "XCHAR* to Pascal style byte counted unicode string") \
	X(DOUBLE_,  "E", "E",  "pointer to double")                                  \
	X(CSTRING_, "F", "F%", "reference to a null terminated unicode string")      \
	X(PSTRING_, "G", "G%", "reference to a byte counted unicode string")         \
	X(USHORT,   "H", "H",  "unsigned 2 byte int")                                \
	X(WORD,     "H", "H",  "unsigned 2 byte int")                                \
	X(SHORT,    "I", "I",  "signed 2 byte int")                                  \
	X(LONG,     "J", "J",  "signed 4 byte int")                                  \
	X(FP,       "K", "K%", "pointer to struct FP")                               \
	X(BOOL_,    "L", "L",  "reference to a boolean")                             \
	X(SHORT_,   "M", "M",  "reference to signed 2 byte int")                     \
	X(LONG_,    "N", "N",  "reference to signed 4 byte int")                     \
	X(LPOPER,   "P", "Q",  "pointer to OPER struct (never a reference type)")    \
	X(LPXLOPER, "R", "U",  "pointer to XLOPER struct")                           \
	X(VOLATILE, "!", "!",  "called every time sheet is recalculated")            \
	X(UNCALCED, "#", "#",  "dereferencing uncalculated cells returns old value") \
	X(VOID,     "",  ">",  "return type to use for asynchronous functions")      \
	X(THREAD_SAFE,  "", "$", "declares function to be thread safe")              \
	X(CLUSTER_SAFE, "", "&", "declares function to be cluster safe")             \
	X(ASYNCHRONOUS, "", "X", "declares function to be asynchronous")             \
	X(UINT,     "H", "H",  "unsigned 2 byte int")                                \
	X(INT,      "J", "J",  "signed 4 byte int")                                  \

#define XLL_L(s) L##s
	// XLL_BOOL4, ...
#define XLL_ARG4(a,b,c,d) constexpr const wchar_t* XLL_##a##4 = XLL_L(b);
	XLL_ARG_TYPE(XLL_ARG4)
#undef XLL_ARG4

	// XLL_BOOL, ...
#define XLL_ARG12(a,b,c,d) constexpr const wchar_t* XLL_##a = XLL_L(c);
		XLL_ARG_TYPE(XLL_ARG12)
#undef XLL_ARG12

	// Return description for argument type.
	constexpr std::wstring_view xll_arg_description(std::wstring_view type) noexcept
	{
#define XLL_ARG(a,b,c,d) if (type == XLL_L(b) || type == XLL_L(c)) return XLL_L(d);
		XLL_ARG_TYPE(XLL_ARG)
#undef XLL_ARG
			return L"unknown argument type";
	}
#undef XLL_L
#ifdef _DEBUG
	static_assert(xll_arg_description(L"A") == L"short int used as logical");
	static_assert(xll_arg_description(XLL_DOUBLE) == L"double");
	static_assert(xll_arg_description(L"C%") == L"XCHAR* to C style NULL terminated unicode string");
	static_assert(xll_arg_description(L"C") == L"XCHAR* to C style NULL terminated unicode string");
#endif // _DEBUG

	// Individual argument for an add-in function.
	struct Arg {
		OPER type, name, help, init;

		template<is_char_t T>
		Arg(const wchar_t* type, const T* name, const T* help)
			: type(type), name(name), help(help), init(Missing)
		{}
		template<is_char_t T, class U>
		Arg(const wchar_t* type, const T* name, const T* help, U init)
			: type(type), name(name), help(help), init(init)
		{}
	};

	// Arguments for xlfRegister.
	// https://learn.microsoft.com/en-us/office/client-developer/excel/xlfregister-form-1
#define XLL_REGISTER_ARGS(X) \
X(moduleText,    xltypeStr, "Name of the DLL that contains the function.") \
X(procedure,     xltypeStr, "Name of the function to call as it appears in the DLL code.") \
X(typeText,      xltypeStr, "Signature of result type and function arguments.") \
X(functionText,  xltypeStr, "Name of the function as it appears in the Excel function wizard.") \
X(argumentText,  xltypeStr, "Argument text description for the function.") \
X(macroType,     xltypeInt, "Type of function: 0 for hidden, 1 for function, 2 for macro.") \
X(category,      xltypeStr|xltypeNum, "Category of the function in the Function Wizard.") \
X(shortcutText,  xltypeStr, "A one-character, case-sensitive string that specifies the control key assigned to this command.") \
X(helpTopic,     xltypeStr, "URL of the Help topic for the function.") \
X(functionHelp,  xltypeStr, "Telp text for the function.") \
X(argumentHelp[30], xltypeMulti, "Help text for each argument.") \

#define XLL_REGISTER_OPTS(X) \
X(argumentType[30], xltypeMulti, "Type of each argument.") \
X(argumentName[30], xltypeMulti, "Name of each argument.") \
X(argumentInit[30], xltypeMulti, "Default value of each argument.") \
X(seeAlso,       xltypeMulti, "Names of functions that are related to this function.") \
X(documentation, xltypeStr,  "Documentation for the function.") \

	struct Opts {
#define XLL_REGISTER_OPT(name, type, help) OPER name;
		XLL_REGISTER_OPTS(XLL_REGISTER_OPT)
#undef XLL_REGISTER_OPT
	};

	class Args {
	public:
#define XLL_REGISTER_ARG(name, type, help) OPER name;
		XLL_REGISTER_ARGS(XLL_REGISTER_ARG)
#undef XLL_REGISTER_ARG
		Opts opts;
		INT32 size_ = offsetof(Args, argumentHelp)/sizeof(OPER);
	public:
		constexpr INT32 size() const
		{
			return size_;
		}
		// Return XLOPER12 for xlfRegister.
		XLOPER12 Multi() const
		{
			return Multi12(1, size(), (XLOPER12*)(&(this->moduleText)));
		}

		bool Hidden() const
		{
			return macroType == 0;
		}
		Args& Hide()
		{
			macroType = 0;

			return *this;
		}

		Args& Documentation(std::string_view doc)
		{
			opts.documentation = doc;

			return *this;
		}
		Args& Documentation(std::wstring_view doc)
		{
			opts.documentation = doc;

			return *this;
		}
		/*
		Args& SeeAlso(const std::initializer_list<std::string_view>& see_also)
		{
			for (const auto& s : see_also) {
				seeAlso.append(OPER(s));
			}
			return *this;
		}
		Args& SeeAlso(const std::initializer_list<std::wstring_view>& see_also)
		{
			for (const auto& s : see_also) {
				seeAlso.append(OPER(s));
			}
			return *this;
		}
		*/
		/*
		bool function() const
		{
			return macroType == 0 || macroType == 1;
		}
		void function(bool f)
		{
			macroType = 1;
		}
		bool macro() const
		{
			return macroType == 2;
		}
		void macro(bool m)
		{
			macroType = 2;
		}
		*/
		/*
		// Type of function result.
		constexpr std::wstring_view resultType() const
		{
			return view(typeText, typeText.val.str[2] == '%' ? 2 : 1);
		}
		*/
	};

	struct Macro : public Args {
		template<is_char_t T>
		Macro(const T* procedure, const T* functionText, const T* shortcut = nullptr)
			: Args{ .procedure = OPER(procedure),
					.functionText = OPER(functionText),
					.macroType = OPER(2),
					.shortcutText = shortcut ? OPER(shortcut) : OPER{} }
		{}
		Macro(const Macro&) = default;
		Macro& operator=(const Macro&) = default;
		~Macro() = default;
	};

	struct Function : public Args {
		template<is_char_t T>
		Function(const wchar_t* type, const T* procedure, const T* functionText)
			: Args{ .procedure = OPER(procedure),
					.typeText = OPER(type),
					.functionText = OPER(functionText),
					.macroType = OPER(1) }
		{
		}
		Function(const Function&) = default;
		Function(Function&&) noexcept = default;
		Function& operator=(const Function&) = default;
		Function& operator=(Function&&) noexcept = default;
		~Function() = default;

		Function& Arguments(const std::initializer_list<Arg>& args)
		{
			ensure(args.size() < 30);
			int i = 0;
			OPER comma(L"");
			for (const auto& arg : args) {
				typeText.append(arg.type);
				argumentText.append(comma.append(arg.name));
				argumentHelp[i++] = arg.help;
				
				opts.argumentType[i] = arg.type;
				opts.argumentName[i] = arg.name;
				opts.argumentInit[i] = arg.init;
				comma = OPER(L", ");
			}
			// Workaround for Excel 2013 argumentHelp bug.
			argumentHelp[i++] = OPER(L"");
			size_ += i;

			return *this;
		}

		template<is_char_t T>
		Function& Category(const T* category_)
		{
			category = category_;

			return *this;
		}
		template<is_char_t T>
		Function& FunctionHelp(const T* functionHelp_)
		{
			functionHelp = functionHelp_;

			return *this;
		}
		template<is_char_t T>
		Function& HelpTopic(const T* helpTopic_)
		{
			helpTopic = helpTopic_;

			return *this;
		}
		Function& Uncalced()
		{
			typeText.append(XLL_UNCALCED);

			return *this;
		}
		Function& Volatile()
		{
			typeText.append(XLL_VOLATILE);

			return *this;
		}
		Function& ThreadSafe()
		{
			typeText.append(XLL_THREAD_SAFE);

			return *this;
		}
		Function& Asynchronous()
		{
			typeText.append(XLL_ASYNCHRONOUS);

			return *this;
		}
		Function& Hide()
		{
			macroType = OPER(0);

			return *this;
		}
	};


} // namespace xll