// Stand-in for Microsoft's ppltasks.h when building with MinGW: the drawing library only starts background tasks with it (this plug-in uses none).
#pragma once
#include <future>
#include <memory>
#include <thread>
#include <utility>
namespace concurrency {
template <class T> struct task;
template <> struct task<void> {
	task() = default;
	template <class F> explicit task(F&& f) { start(std::forward<F>(f), {}); }
	template <class F> task then(F&& f) const { task t; t.start(std::forward<F>(f), done); return t; }
private:
	template <class F> void start(F&& f, std::shared_future<void> before)
	{
		auto p = std::make_shared<std::promise<void>>();
		done = p->get_future().share();
		std::thread([p, before, f = std::forward<F>(f)]() mutable { if (before.valid()) before.wait(); f(); p->set_value(); }).detach();
	}
	std::shared_future<void> done;
};
}
