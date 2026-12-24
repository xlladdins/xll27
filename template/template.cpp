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