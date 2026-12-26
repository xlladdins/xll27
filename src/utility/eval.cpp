// eval.cpp - xlfEvauate
#include "xll.h"

using namespace xll;

AddIn xai_eval(
	Function(XLL_LPOPER, L"xll_eval", L"EVAL")
	.Arguments({
		Arg(XLL_LPOPER, L"expr", L"is an Excel expression to evaluate."),
	})
	.Category(L"XLL")
	.FunctionHelp(L"Evaluate an Excel expression.")
);
LPXLOPER12 WINAPI xll_eval(LPXLOPER12 px)
{
#pragma XLLEXPORT
	static OPER result;

	try {
		result = Excel(xlfEvaluate, *px);
	}
	catch (const std::exception& ex) {
		XLL_ERROR(ex.what());
		result = ErrValue;
	}
	catch (...) {
		XLL_ERROR(__FUNCTION__ ": unknown exception");
		result = ErrValue;
	}

	return &result;
}