/**
 * @file    budget_repository.hpp
 * @brief   Storage of budgets (interface)
 * @author  Drazen Plavsic
 * @date    2026-12-11
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "domain/planning/budget.hpp"
#include "domain/shared/uuid.hpp"

namespace smartfi::domain {

class BudgetRepository {
  public:
    virtual ~BudgetRepository() = default;

    virtual std::optional<Budget> find(const Uuid& book_id, const Uuid& id) = 0;

    /// All budgets of the book that are not deleted.
    virtual std::vector<Budget> list(const Uuid& book_id) = 0;

    virtual void add(const Budget& budget) = 0;

    /// Stores the budget if the stored version is still expected_version.
    /// Returns false if someone else changed it first.
    virtual bool save(const Budget& budget, std::int32_t expected_version) = 0;
};

}  // namespace smartfi::domain
