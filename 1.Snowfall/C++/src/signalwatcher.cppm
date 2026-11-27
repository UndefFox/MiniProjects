module;

#include <csignal>

export module signalwatcher;
import std;
import forwardlist;


export class SignalWatcher;
static ForwardList<SignalWatcher*> subscribers;

typedef unsigned char watcherEventsType_t;
/** @brief The list of available interupts to watch.
 *
 *  _SIZE must not be used and always be the last element.
 */
export enum class WatcherEvents : watcherEventsType_t {
	TERMINAL_SIZE_CHANGED = 0,
	INTERRUPT,
	_SIZE
};

/** @brief Watches for signals and buffers flags till SignalWatcher::pullFlag
 *         call.
 *
 *  The implementation only supports UNIX signals handling. Class is fully lock
 *  free. Watching start after innitialization. Only signals after creation of
 *  variable are registered.
 */
class SignalWatcher {
public:

    SignalWatcher() :
        flags()
    {
        if (subscribers.empty()) {
            std::signal(SIGWINCH, callback);
            std::signal(SIGINT, callback);
        }

        subscribers.emplace_front(this);
    }
	SignalWatcher(const SignalWatcher& s) = delete;
    ~SignalWatcher() {
        subscribers.erase(this);

        if (subscribers.empty()) {
            std::signal(SIGWINCH, SIG_IGN);
            std::signal(SIGINT, SIG_IGN);
        }
    }

private:
	std::array<std::atomic_flag, (watcherEventsType_t)WatcherEvents::_SIZE> flags;


public:
	/** @brief Returns if the signal was caught. The flag ressets after the call.
	 *
	 *  @p index Which event's flag must be checked.
	 */
    bool checkAndClearFlag(WatcherEvents index) {
        bool result = flags[(watcherEventsType_t)index].test();
        flags[(watcherEventsType_t)index].clear();

        return result;
    }

private:
    static void notifyWatchers(WatcherEvents flag) {
        for (auto& watcher : subscribers) {
            watcher->flags[(watcherEventsType_t)flag].test_and_set();
        }
    }
    static void callback(int signal) {
        switch (signal) {
        case SIGWINCH: notifyWatchers(WatcherEvents::TERMINAL_SIZE_CHANGED); return;
        case SIGINT: notifyWatchers(WatcherEvents::INTERRUPT); return;
        }
    }
};


