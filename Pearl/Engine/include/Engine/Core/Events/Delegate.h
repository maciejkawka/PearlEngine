#pragma once

#include "Core/Utils/Assert.h"

#include <utility>

namespace PrCore {

	template<typename T>
	class Delegate;

	template<typename Ret, typename... Args>
	class Delegate<Ret(Args...)> {
	public:
		Delegate() = default;

		template<auto Func, typename T>
		void Connect(T* p_obj)
		{
			PR_ASSERT(p_obj != nullptr, "Delegate object is nullptr!");

			m_object = const_cast<void*>(static_cast<const void*>(p_obj));
			m_stub   = &Stub<Func, T>;
			m_tag    = &s_tag<Func, T>;
		}

		void Disconnect()
		{
			m_object = nullptr;
			m_stub   = nullptr;
			m_tag    = nullptr;
		}

		bool IsConnected() const
		{ 
			return m_stub != nullptr; 
		}

		explicit operator bool() const
		{ 
			return IsConnected(); 
		}

		Ret operator()(Args... p_args) const
		{
			return Invoke(std::forward<Args>(p_args)...);
		}

		Ret Invoke(Args... p_args) const
		{
			PR_ASSERT(m_stub != nullptr, "Delegate function is nullptr!");
			return m_stub(m_object, std::forward<Args>(p_args)...);
		}

		bool operator==(const Delegate& p_other) const
		{
			return IsConnected() &&
				m_object == p_other.m_object &&
				m_tag == p_other.m_tag;
		}

		bool operator!=(const Delegate& p_other) const
		{
			return !(*this == p_other);
		}

	private:
		using StubFunc = Ret(*)(void*, Args...);

		template<auto Func, typename T>
		static Ret Stub(void* p_obj, Args... p_args)
		{
			return (static_cast<T*>(p_obj)->*Func)(std::forward<Args>(p_args)...);
		}

		// One unique address per (Func, T) pair - used only for identity.
		template<auto Func, typename T>
		inline static char s_tag = 0;

		void*       m_object{ nullptr };
		StubFunc    m_stub{ nullptr };
		const void* m_tag{ nullptr };
	};
}
