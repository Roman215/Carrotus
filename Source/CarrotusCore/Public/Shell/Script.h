#pragma once

#include <coroutine>
#include <cstdlib>
#include <optional>
#include <utility>

namespace Carrotus
{
	class FScriptRun;

	/** Awaited by a script, it goes on in the next step. */
	struct FNextStep
	{
	};

	namespace Scripts
	{
		struct FPromiseBase
		{
			/** Hands on to whatever awaited this script. */
			struct FEnd
			{
				bool await_ready() const noexcept { return false; }
				template <typename TPromise>
				std::coroutine_handle<> await_suspend(std::coroutine_handle<TPromise> Ended) const noexcept
				{
					const std::coroutine_handle<> Next = Ended.promise().Parent;
					return Next ? Next : std::noop_coroutine();
				}
				void await_resume() const noexcept {}
			};

			struct FWait
			{
				FScriptRun& Run;

				bool await_ready() const noexcept { return false; }
				inline void await_suspend(std::coroutine_handle<> Waiting) const noexcept;
				void await_resume() const noexcept {}
			};

			std::suspend_always initial_suspend() const noexcept { return {}; }
			FEnd final_suspend() const noexcept { return {}; }
			void unhandled_exception() const noexcept { std::abort(); }

			std::coroutine_handle<> Parent;
			FScriptRun* Run = nullptr;
		};
	}

	/**
	 * What a game does one thing after another over many steps, written down as just that. A script awaits FNextStep to let
	 * a step pass, or another script to have it done first. It begins when it is awaited, or given to an FScriptRun.
	 */
	template <typename TResult = void>
	class TScript
	{
	public:
		struct promise_type;
		using FHandle = std::coroutine_handle<promise_type>;

		TScript(TScript&& Other) noexcept : Handle(std::exchange(Other.Handle, nullptr)) {}
		TScript& operator=(TScript&& Other) noexcept
		{
			std::swap(Handle, Other.Handle);
			return *this;
		}
		~TScript()
		{
			if (Handle)
			{
				Handle.destroy();
			}
		}

		bool IsOver() const { return Handle.done(); }

		auto operator co_await() const& noexcept { return FAwaited{Handle}; }

	private:
		friend class FScriptRun;

		struct FAwaited
		{
			FHandle Child;

			bool await_ready() const noexcept { return false; }
			template <typename TPromise>
			std::coroutine_handle<> await_suspend(std::coroutine_handle<TPromise> Parent) const noexcept
			{
				Child.promise().Parent = Parent;
				Child.promise().Run = Parent.promise().Run;
				return Child;
			}
			TResult await_resume() const { return Child.promise().Take(); }
		};

		explicit TScript(FHandle InHandle) : Handle(InHandle) {}

		FHandle Handle;
	};

	namespace Scripts
	{
		struct FWaitingPromise : FPromiseBase
		{
			FWait await_transform(FNextStep) const noexcept { return {*Run}; }
			template <typename TOther>
			auto await_transform(const TScript<TOther>& Other) const noexcept
			{
				return Other.operator co_await();
			}
		};
	}

	template <typename TResult>
	struct TScript<TResult>::promise_type : Scripts::FWaitingPromise
	{
		TScript get_return_object() { return TScript(FHandle::from_promise(*this)); }
		void return_value(TResult InResult) { Result = std::move(InResult); }
		TResult Take() { return std::move(*Result); }

		std::optional<TResult> Result;
	};

	template <>
	struct TScript<void>::promise_type : Scripts::FWaitingPromise
	{
		TScript<void> get_return_object() { return TScript<void>(FHandle::from_promise(*this)); }
		void return_void() const noexcept {}
		void Take() const noexcept {}
	};

	/** Runs a script, a step at a time. */
	class FScriptRun
	{
	public:
		FScriptRun() = default;
		FScriptRun(const FScriptRun&) = delete;
		FScriptRun& operator=(const FScriptRun&) = delete;

		/** Its first part, up to where it waits, runs in the next step. */
		void Begin(TScript<> Script)
		{
			Root.emplace(std::move(Script));
			Root->Handle.promise().Run = this;
			Waiting = Root->Handle;
		}

		/** Goes on to where the script waits next; false once it is over. */
		bool Step()
		{
			if (Waiting)
			{
				std::exchange(Waiting, nullptr).resume();
			}
			return static_cast<bool>(Waiting);
		}

	private:
		friend struct Scripts::FPromiseBase::FWait;

		std::optional<TScript<>> Root;
		std::coroutine_handle<> Waiting;
	};

	void Scripts::FPromiseBase::FWait::await_suspend(std::coroutine_handle<> Waiting) const noexcept
	{
		Run.Waiting = Waiting;
	}
}
