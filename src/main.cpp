#include "finance/ConsoleApp.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    try {
        std::filesystem::path statePath = "data/state.csv";
        bool asciiMode = false;
        for (int i = 1; i < argc; ++i) {
            const std::string argument = argv[i];
            if (argument == "--help") {
                std::cout << "Cách dùng: student_finance [--data PATH] [--ascii] [--help]\n"
                          << "  --data PATH  File trạng thái (mặc định: data/state.csv)\n"
                          << "  --ascii      Dùng ký tự # trong biểu đồ\n";
                return 0;
            }
            if (argument == "--ascii") {
                asciiMode = true;
            } else if (argument == "--data") {
                if (i + 1 == argc || std::string(argv[i + 1]).empty() || std::string(argv[i + 1]).rfind("--", 0) == 0) {
                    throw std::invalid_argument("--data cần một đường dẫn.");
                }
                statePath = std::filesystem::u8path(argv[++i]);
            } else {
                throw std::invalid_argument("Tùy chọn không hợp lệ: " + argument + ". Xem --help.");
            }
        }
        return finance::ConsoleApp(std::cin, std::cout, statePath, asciiMode).run();
    } catch (const std::exception& error) {
        std::cerr << "Lỗi: " << error.what() << '\n';
        return 1;
    }
}
