#include "MenuCallbacks.h"

namespace MenuCallbacks
{
	Processor::Processor(CallbackProcessor* a_inner, std::span<const Replacement> a_replacements) :
		inner(a_inner),
		replacements(a_replacements)
	{}

	void Processor::Process(const RE::GString& a_methodName, CallbackFn* a_method)
	{
		const auto replacement = std::ranges::find(replacements, std::string_view{ a_methodName.c_str() }, &Replacement::name);
		if (a_method && replacement != replacements.end()) {
			*replacement->original = a_method;
			a_method = replacement->callback;
		}
		inner->Process(a_methodName, a_method);
	}
}
