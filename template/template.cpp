#include "template.h"

using namespace xll;

AddIn xai_template(
	Function(XLL_DOUBLE, L"xll_template", L"TEMPLATE")
	.Arguments({Arg(XLL_DOUBLE, L"x", L"is an argument.")})
	.Category(L"XLL")
	.FunctionHelp(L"Template for Excel add-in.")
	.Documentation(LR"(
This is a template for creating Excel add-ins using the XLL interface.
)")
);	
double WINAPI xll_template(double x)
{
#pragma XLLEXPORT
	return 2*x;
}

/*
// Press Alt-F8 then type MACRO to run.
AddIn xai_macro(Macro(L"xll_macro", L"MACRO"));
int WINAPI xll_macro(void)
{
#pragma XLLEXPORT
	try {
		ensure(Excel(xlcAlert, "你好, мир!", 1) == true);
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
*/