#pragma once

#include "common.h"
#include "formula.h"

#include <functional>
#include <unordered_set>
#include <optional>
#include <vector>

class Sheet;

class Cell : public CellInterface
{
public:
    Cell(SheetInterface &sheet);
    ~Cell();

    void Set(std::string text);
    void Clear();

    Value GetValue() const override;
    std::string GetText() const override;
    std::vector<Position> GetReferencedCells() const override;

    // Инвалидирует кеш ячейки и всех зависимых ячеек
    void InvalidateCache();

private:
    class Impl
    {
    public:
        virtual Value GetValue() const = 0;
        virtual std::string GetText() const = 0;
        virtual std::vector<Position> GetReferencedCells() const = 0;
        virtual ~Impl() = default;
    };

    class EmptyImpl : public Impl
    {
    public:
        Value GetValue() const override;
        std::string GetText() const override;
        std::vector<Position> GetReferencedCells() const override { return {}; }
    };

    class TextImpl : public Impl
    {
    public:
        explicit TextImpl(std::string text);
        Value GetValue() const override;
        std::string GetText() const override;
        std::vector<Position> GetReferencedCells() const override { return {}; }

    private:
        std::string text_;
    };

    class FormulaImpl : public Impl
    {
    public:
        explicit FormulaImpl(std::string text, SheetInterface &sheet);
        Value GetValue() const override;
        std::string GetText() const override;
        std::vector<Position> GetReferencedCells() const override;
        mutable std::optional<CellInterface::Value> value_;

    private:
        std::unique_ptr<FormulaInterface> formula_ptr_;
        SheetInterface &sheet_;
    };

    std::unique_ptr<Impl> impl_;
    SheetInterface &sheet_;
    std::unordered_set<Cell *> cell_references_;   // граф зависимостей ячеек от зависимой к определяющим
    std::unordered_set<Cell *> cell_dependencies_; // граф зависимостей ячеек от определяющих к зависимым
};