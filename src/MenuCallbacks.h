#pragma once

namespace MenuCallbacks
{
	using CallbackFn = RE::FxDelegateHandler::CallbackFn;
	using CallbackProcessor = RE::FxDelegateHandler::CallbackProcessor;

	struct Replacement
	{
		std::string_view name;
		CallbackFn*      callback;
		CallbackFn**     original;  // Receives the engine callback, stays null if the menu does not register it
	};

	// Given to a menu in place of the engine's processor while it registers its Scaleform callbacks:
	// forwards every callback to the engine, swapping the replaced ones
	class Processor : public CallbackProcessor
	{
	public:
		Processor(CallbackProcessor* a_inner, std::span<const Replacement> a_replacements);

		void Process(const RE::GString& a_methodName, CallbackFn* a_method) override;

	private:
		CallbackProcessor*           inner;
		std::span<const Replacement> replacements;
	};
}
