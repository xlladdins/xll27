// alert_level.cpp - alert level functions
#pragma warning(disable: 4996)
#include "xll.h"
//
using namespace xll;

XLL_CONST(INT, XLL_ALERT_ERROR, XLL_ALERT_ERROR,
	"ALERT.LEVEL flag for errors[1].", "XLL", "")
XLL_CONST(INT, XLL_ALERT_WARNING, XLL_ALERT_WARNING,
	"ALERT.LEVEL flag for warnings[2].", "XLL", "")
XLL_CONST(INT, XLL_ALERT_INFORMATION, XLL_ALERT_INFORMATION,
		"ALERT.LEVEL flag for information[4].", "XLL", "")

	/*
.Documentation(LR"(
The xll library can report errors, warnings, and information using pop-up alerts.
These can be turned on or off using any sum of <code>XLL_ALERT_ERROR()</code>,
<code>XLL_ALERT_WARNING()</code>, or <code>XLL_ALERT_INFORMATION()</code> flags.
The function returns the previous mask and the argument
is stored at <code>HKEY_CURRENT_USER\Software\KALX\xll\xll_alert_level</code>
in the registry to persist across Excel sessions.
)")*/

AddIn xai_alert_level(
	Function(XLL_INT, L"xll_alert_level_", L"XLL.ALERT.LEVEL")
	.Arguments({
		Arg(XLL_INT, L"level", L"is the alert level mask to set."),
	})
	.FunctionHelp(L"Set the current alert level using a mask and return the old mask.")
	.Category(L"XLL")
);
int WINAPI xll_alert_level_(int level)
{
#pragma XLLEXPORT
	int mask = get_alert_mask();

	if (level) {
		set_alert_mask(level);
	}

	return mask;
}