// xladdin.h - Arguments for Excel function and macro registration.
// Copyright (c) KALX, LLC. All rights reserved. No warranty made.
#pragma once
#include "xlon.h"
#include "xlregister.h"

// Function returning a constant value.
#define XLL_CONST(type, name, value, help, category, topic) \
const xll::AddIn xai_ ## name (xll::Function(XLL_##type, "_xll_" #name, #name) \
.Arguments({}).FunctionHelp(help).Category(category).HelpTopic(topic)); \
extern "C" __declspec(dllexport) type WINAPI xll_ ## name () { return value; }

namespace xll {

	// Create add-in to be registered with Excel.
	class AddIn {
		Args args;

		// Auto<Register> function with Excel
		void Register()
		{
			const Auto<xll::Register> xao_reg([&]() -> int {
				try {
					OPER regid = XlfRegister(&args);
					if (regid.type() != xltypeNum) {
						const auto err = OPER(L"AddIn: failed to register: ").append(args.functionText);
						XLL_WARNING(StrView(err));
					}
				}
				catch (const std::exception& ex) {
					XLL_ERROR(ex.what());

					return FALSE;
				}
				catch (...) {
					XLL_ERROR("AddIn::Auto<Register>: unknown exception");

					return FALSE;
				}
				return TRUE;
				}
			);
		}

		// Auto<Unregister> function with Excel
		void Unregister()
		{
			const Auto<xll::Unregister> xao_unreg([text = args.functionText]() {
				try {
					if (!XlfUnregister(text)) {
						const auto err = OPER(L"AddIn: failed to unregister: ").append(text);
						XLL_WARNING(StrView(err));

						return FALSE;
					}
				}
				catch (const std::exception& ex) {
					XLL_ERROR(ex.what());

					return FALSE;
				}
				catch (...) {
					XLL_ERROR("AddIn::Auto<Unregister>: unknown exception");

					return FALSE;
				}

				return TRUE;
				}
			);
		}
	public:
		AddIn() = default;
		AddIn(const Args& args)
			: args(args)
		{
			Register();
			Unregister();
		}
		AddIn(const AddIn&) = delete;
		AddIn& operator=(const AddIn&) = delete;
		~AddIn() = default;
	};
} // namespace xll