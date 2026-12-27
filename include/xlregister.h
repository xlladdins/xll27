// register.h - Excel function and macro registration.
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.
#pragma once
#include "xlargs.h"

namespace xll {

	// Really unregister a function.
	// https://learn.microsoft.com/en-us/office/client-developer/excel/xlfunregister-form-1
	// https://docs.microsoft.com/en-us/office/client-developer/excel/known-issues-in-excel-xll-development#unregistering-xll-commands-and-functions
	// https://stackoverflow.com/questions/15343282/how-to-remove-an-excel-udf-programmatically
	inline bool XlfUnregister(const OPER& procedure)
	{
		OPER regid = Excel(xlfEvaluate, procedure);
		if (xltype(regid) != xltypeNum) {
			
			XLL_WARNING(StrView(OPER(L"XlfUnregister: procedure not registered: ").append(procedure)));

			return false;
		}
		Excel(xlfSetName, procedure);

		regid = Excel(xlfRegister, Excel(xlGetName),
			OPER("xlAutoRemove"), OPER(XLL_SHORT), procedure, Missing, OPER(2));
		Excel(xlfSetName, procedure);

		return Excel(xlfUnregister, regid) == true;
	}

	// Fix name mangling.
	inline void procedure(OPER& p)
	{
		// Strip leading underscore from C function
		if (p.val.str[0] > 0 and p.val.str[1] == L'_') {
			p = OPER(std::basic_string_view<XCHAR>(p.val.str + 2, p.val.str[0] - 1));
		}
		// Prepend question mark for C++ name mangling.
		else if (p.val.str[0] > 0 and p.val.str[1] != L'?') {
			p = OPER(L"?").append(p);
		}
	}

	// Append "!0" to url if missing.
	inline void helpTopic(OPER& ht)
	{
		const auto help = StrView(ht);
		if (help.starts_with(L"http") && !help.ends_with(L"!0")) {
			ht.append(L"!0");
		}
	}

	// Register a function or macro to be called by Excel.
	// https://learn.microsoft.com/en-us/office/client-developer/excel/xlfregister-form-1
	inline OPER XlfRegister(Args* pargs)
	{
		pargs->moduleText = Excel(xlGetName);
		procedure(pargs->procedure);
		helpTopic(pargs->helpTopic);

		XLOPER12 args = Multi12(1, pargs->size(), &(pargs->moduleText));

		OPER ret = Excelv(xlfRegister, args);
		OPER o;
		OPER o2 = Multi(1, L"foo", true);
		o2 = Multi12(1, 20, &(pargs->moduleText));
		o = Excel(xlfSetName, OPER(L"foo"), args);
		o = Excel(xlfGetName, OPER(L"foo"));
		o = Excel(xlfEvaluate, o);

		return ret;
	}

} // namespace xll