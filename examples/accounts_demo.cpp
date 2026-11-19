#include "finance/FinanceManager.h"

#include <exception>
#include <iostream>

int main() {
    try {
        finance::FinanceManager manager;
        manager.addAccount("Tiền mặt", finance::AccountType::Cash, 500000);
        manager.addAccount("Ngân hàng", finance::AccountType::Bank, 1000000);
        manager.addAccount("Ví điện tử", finance::AccountType::EWallet, 0);
        std::cout << "DEMO PHẦN CHÁNH HƯNG — chưa phải ứng dụng hoàn chỉnh\n";
        for (const auto& item : manager.accounts()) {
            const auto& account = item.second;
            std::cout << account.id() << " | " << account.name() << " | "
                      << finance::accountTypeName(account.type()) << " | "
                      << manager.balance(account.id()) << " VND\n";
        }
        std::cout << "Tổng số dư: " << manager.totalBalance() << " VND\n"
                  << "Giao dịch, ngân sách, định kỳ, CSV và terminal: chờ các thành viên triển khai.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Lỗi: " << error.what() << '\n';
        return 1;
    }
}
