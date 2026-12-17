#include "finance/RecurringScheduler.h"

#include "finance/FinanceManager.h"
#include "finance/RecurringExpense.h"

#include <memory>
#include <set>
#include <utility>
#include <vector>

namespace finance {

Id RecurringScheduler::addRule(const FinanceManager& manager, Id accountId, Money amount,
                               std::string category, std::string description, Date start) {
    static_cast<void>(manager.account(accountId));
    const Id id = nextRuleId_;
    const Id nextId = checkedAdd(id, 1);
    rules_.try_emplace(id, id, accountId, amount, std::move(category), std::move(description), start);
    nextRuleId_ = nextId;
    return id;
}

std::size_t RecurringScheduler::simulate(FinanceManager& manager, const Date& target) {
    std::set<std::pair<Id, std::string>> recorded;
    for (const auto& transaction : manager.transactions()) {
        if (transaction->ruleId() > 0) {
            recorded.emplace(transaction->ruleId(), transaction->period());
        }
    }

    std::vector<std::unique_ptr<Transaction>> batch;
    Id nextId = manager.nextTransactionId();
    const int targetMonth = target.year() * 12 + target.month() - 1;
    for (const auto& [id, rule] : rules_) {
        const Date& start = rule.startDate();
        for (int month = start.year() * 12 + start.month() - 1; month <= targetMonth; ++month) {
            const Date due = rule.dueDate(month / 12, month % 12 + 1);
            if (target < due) {
                break;
            }
            std::string period = due.monthKey();
            if (recorded.count({id, period}) != 0) {
                continue;
            }
            batch.push_back(std::make_unique<RecurringExpense>(
                nextId, due, rule.amount(), rule.accountId(), rule.category(), rule.description(),
                id, std::move(period)));
            nextId = checkedAdd(nextId, 1);
        }
    }

    const auto count = batch.size();
    manager.recordRecurringBatch(std::move(batch));
    return count;
}

}
