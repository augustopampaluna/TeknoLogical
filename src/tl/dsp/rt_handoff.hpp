#pragma once

#include <atomic>

namespace tl {

// Lock-free handoff of a heap object from the UI thread to the audio thread.
//
// - The UI thread creates the object and calls publish(). Ownership passes to
//   the handoff.
// - The audio thread calls update() at the start of process(). It adopts the
//   newest published object and retires the one it was using. It never
//   allocates, frees or blocks.
// - The UI thread calls collect() regularly (e.g. from a widget's step()) to
//   free retired objects outside the audio thread.
//
// Single producer (UI thread) and single consumer (audio thread) only.
template <typename T>
struct RtHandoff {
	// Read only from the audio thread.
	T* current = nullptr;

	RtHandoff() : pending(nullptr), retired(nullptr) {}

	~RtHandoff() {
		delete pending.load();
		delete retired.load();
		delete current;
	}

	// UI thread: hand a new object to the audio thread. An older object that
	// was published but not adopted yet is freed here.
	void publish(T* next) {
		collect();
		T* skipped = pending.exchange(next, std::memory_order_acq_rel);
		delete skipped;
	}

	// UI thread: free the object the audio thread has stopped using.
	void collect() {
		T* old = retired.exchange(nullptr, std::memory_order_acq_rel);
		delete old;
	}

	// Audio thread: adopt the newest published object.
	// Returns true when `current` changed. If the previous retired object has
	// not been collected yet, the swap waits for the next call, so the audio
	// thread never has to free memory.
	bool update() {
		if (pending.load(std::memory_order_relaxed) == nullptr)
			return false;
		if (retired.load(std::memory_order_acquire) != nullptr)
			return false;

		T* next = pending.exchange(nullptr, std::memory_order_acq_rel);
		if (!next)
			return false;

		T* old = current;
		current = next;
		retired.store(old, std::memory_order_release);
		return true;
	}

private:
	std::atomic<T*> pending;
	std::atomic<T*> retired;
};

}  // namespace tl
