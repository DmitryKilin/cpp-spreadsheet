#include "formula.h"

#include "FormulaAST.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <sstream>
#include <regex>

using namespace std::literals;

std::ostream &operator<<(std::ostream &output, FormulaError fe)
{
    return output << fe.ToString();
};

namespace
{
    class Formula : public FormulaInterface
    {
    public:
        // Реализуйте следующие методы:
        explicit Formula(std::string expression)
        try : ast_(ParseFormulaAST(expression)) {}
        catch (...)
        {
            throw FormulaException("Попытка записать синтаксически некорректную формулу !");
        }

        Value Evaluate(const SheetInterface &sheet) const override
        {
            std::function<double(Position)> args = [&sheet](const Position pos) -> double
            {
                if (!pos.IsValid())
                {
                    throw FormulaError(FormulaError::Category::Ref);
                }

                const CellInterface *cell = sheet.GetCell(pos);
                if (cell == nullptr)
                {
                    return 0.0;
                }

                auto cell_value = cell->GetValue();
                if (std::holds_alternative<double>(cell_value))
                {
                    return std::get<double>(cell_value);
                }

                if (std::holds_alternative<std::string>(cell_value))
                {
                    const std::string &str_value = std::get<std::string>(cell_value);
                    if (str_value.empty())
                    {
                        return 0.0;
                    }

                    // Проверяем, является ли строка числом
                    std::regex pattern("^[-+]?(\\d+\\.?\\d*|\\.\\d+)([eE][-+]?\\d+)?$");
                    if (std::regex_match(str_value, pattern))
                    {
                        try
                        {
                            return std::stod(str_value);
                        }
                        catch (...)
                        {
                            throw FormulaError(FormulaError::Category::Value);
                        }
                    }

                    // Если ячейку, чей индекс входит в формулу, нельзя проинтерпретировать как число,
                    // возникает ошибка нового типа: FormulaError — нет значения #VALUE!
                    throw FormulaError(FormulaError::Category::Value);
                }

                if (std::holds_alternative<FormulaError>(cell_value))
                {
                    throw std::get<FormulaError>(cell_value);
                }

                // По умолчанию возвращаем 0 для неизвестных типов
                return 0.0;
            };

            try
            {
                return ast_.Execute(args);
            }
            catch (const FormulaError &evaluate_error)
            {
                return evaluate_error;
            }
        }

        std::string
        GetExpression() const override
        {
            std::ostringstream out;
            ast_.PrintFormula(out);

            return out.str();
        }

        std::vector<Position> GetReferencedCells() const override
        {
            std::vector<Position> cells;
            for (const auto &cell : ast_.GetCells())
            {
                if (cell.IsValid())
                {
                    cells.push_back(cell);
                }
            }
            std::sort(cells.begin(), cells.end());
            cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
            return cells;
        }

    private:
        FormulaAST ast_;
    };
} // namespace

std::unique_ptr<FormulaInterface> ParseFormula(std::string expression)
{
    return std::make_unique<Formula>(std::move(expression));
}
