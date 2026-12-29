// dllmain.cpp : Defines the entry point for the DLL application.
// Copyright (c) KALX, LLC. All rights reserved. No warranty is made.

#define WINDOWS_LEAN_AND_MEAN                   
#include <Windows.h>

//HMODULE xll::xllModule = nullptr;

BOOL APIENTRY DllMain(HMODULE /*module*/, DWORD  dwReason, LPVOID)
{
	switch (dwReason)
	{
	case DLL_PROCESS_ATTACH:
		//xll::xllModule = module;
		break;
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
	case DLL_PROCESS_DETACH:
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

