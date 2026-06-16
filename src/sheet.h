#pragma once

#include "cell.h"
#include "common.h"

#include <functional>
#include <unordered_map>
#include <cmath>

// using Table = std::vector<std::vector<std::unique_ptr<Cell>>>;
// Хэш-функция для Position, необходима для использования в unordered_map
const int HASH_SPICE = static_cast<int>(std::log2(Position::MAX_COLS));
namespace std
{
    template <>
    struct hash<Position>
    {
        size_t operator()(const Position &pos) const
        {
            // Простая хэш-функция, объединяющая row и col
            // return hash<int>()(pos.row) ^ (hash<int>()(pos.col) << 1);
            return (static_cast<size_t>(pos.row) << HASH_SPICE) + static_cast<size_t>(pos.col);
        }
    };
}
using Table = std::unordered_map<Position, std::unique_ptr<Cell>>;

class Sheet : public SheetInterface
{
public:
    ~Sheet();

    void SetCell(Position pos, std::string text) override;

    const CellInterface *GetCell(Position pos) const override;
    CellInterface *GetCell(Position pos) override;

    void ClearCell(Position pos) override;

    Size GetPrintableSize() const override;

    void PrintValues(std::ostream &output) const override;
    void PrintTexts(std::ostream &output) const override;

    // Можете дополнить ваш класс нужными полями и методами

private:
    // Можете дополнить ваш класс нужными полями и методами
    Table cells_;
};