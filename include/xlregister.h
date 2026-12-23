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
			OPER err(L"XlfUnregister: procedure not registered: ");
			XLL_WARNING(StrView(err.append(procedure)));

			return false;
		}
		Excel(xlfSetName, procedure);

		regid = Excel(xlfRegister, Excel(xlGetName),
			OPER("xlAutoRemove"), OPER(XLL_SHORT), procedure, Missing, OPER(2));
		Excel(xlfSetName, procedure);

		return Excel(xlfUnregister, regid) == true;
	}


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
		/*
		if (Excel(xlfMatch, Excel(xlfNames, OPER(), 2), 0).xltype() != xltypeNum) {
			XLL_WARNING(L"XlfRegister: xlGetName failed to return a name for the xll");
		}
		*/
		//auto ret = Excel(xlcDefineName, pargs->functionText, pargs->moduleText, Missing, Missing, true);
		//ret = ret;

		XLOPER12 args = Multi12(1, pargs->size(), &(pargs->moduleText));

		return Excelv(xlfRegister, args);
	}

} // namespace xll