#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

namespace {
	std::atomic<bool> stop_requested = false;

	void request_stop(const int) {
		stop_requested.store(true);
	}

	void print_usage() {
		std::cout
			<< "Middle2 Survival bootstrap\n"
			<< "Usage: Middle2SurvivalBootstrap [--once] [--help]\n";
	}
}

int main(const int argc, const char* const argv[]) {
	bool once = false;

	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--once") == 0) {
			once = true;
		}
		else if (std::strcmp(argv[i], "--help") == 0) {
			::print_usage();
			return 0;
		}
		else {
			std::cerr << "Unknown argument: " << argv[i] << '\n';
			::print_usage();
			return 2;
		}
	}

	std::signal(SIGINT, ::request_stop);
	std::signal(SIGTERM, ::request_stop);

	std::cout << "Middle2 Survival bootstrap started\n";

	if (once) {
		std::cout << "Middle2 Survival bootstrap tick 1\n";
		std::cout << "Middle2 Survival bootstrap stopping\n";
		return 0;
	}

	uint64_t tick = 0;

	while (!stop_requested.load()) {
		++tick;
		std::cout << "Middle2 Survival bootstrap tick " << tick << '\n';
		std::this_thread::sleep_for(std::chrono::seconds(1));
	}

	std::cout << "Middle2 Survival bootstrap stopping\n";
	return 0;
}
