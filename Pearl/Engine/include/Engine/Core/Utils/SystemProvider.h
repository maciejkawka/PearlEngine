#pragma once

#include "ISystem.h"
#include "Assert.h"

#include <type_traits>
#include <utility>

// PrSystems is in global namespace for an easy usage.
// It owns the system from Register call untill Unregister call.
// To get the system across the engine call PrSystems::Get<T>()
// Each system type has its own static slot, the lookup is resolved at compile time.
// IMPORTANT!
// If system is not going to be replaced or mocked in unit tests just register the concrete implementation
// There is no need to provide the interface if it is not necessery
class PrSystems {
public:
	// Initalizes and registers system that does not have abstracted interface
	template<typename Impl, typename... Args>
	static Impl* Register(Args&&... p_args)
	{
		return Register<Impl, Impl>(std::forward<Args>(p_args)...);
	}

	// Initalizes and registers system with abstracted interface
	template<typename Interface, typename Impl, typename... Args>
	static Interface* Register(Args&&... p_args)
	{
		static_assert(std::is_base_of_v<PrCore::Utils::ISystem, Interface>, "System does not extend the ISystem!");
		static_assert(std::is_base_of_v<Interface, Impl>, "System implementation does not extend the interface!");
		PR_ASSERT(!Slot<Interface>::instance, "System already registered!");

		Slot<Interface>::instance = new Impl(std::forward<Args>(p_args)...);
		return Slot<Interface>::instance;
	}

	template<typename Interface>
	static void Unregister()
	{
		auto pSystem = Slot<Interface>::instance;
		PR_ASSERT(pSystem, "System is not registered!");

		Slot<Interface>::instance = nullptr;
		delete pSystem;
	}

	template<typename Interface>
	static Interface* Get()
	{
		PR_ASSERT(Slot<Interface>::instance, "System is not registered!");
		return Slot<Interface>::instance;
	}

private:
	template<typename Interface>
	struct Slot {
		inline static Interface* instance = nullptr;
	};
};
