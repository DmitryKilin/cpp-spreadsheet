#include "sheet.h"

#include "cell.h"
#include "common.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <optional>

using namespace std::literals;

Sheet::~Sheet() {}

void Sheet::SetCell(Position pos, std::string text)
{
    if (!pos.IsValid())
    {
        throw InvalidPositionException("SetCell. Invalid position");
    }

    // Для unordered_map мы просто создаем ячейку, если её нет
    auto it = cells_.find(pos);
    if (it == cells_.end() || !it->second)
    {
        cells_[pos] = std::make_unique<Cell>(*this);
    }

    cells_[pos]->Set(std::move(text));
}

const CellInterface *Sheet::GetCell(Position pos) const
{
    if (!pos.IsValid())
    {
        throw InvalidPositionException("GetCell. Invalid position");
    }

    auto it = cells_.find(pos);
    if (it == cells_.end() || !it->second)
    {
        return nullptr;
    }

    return it->second.get();
}

CellInterface *Sheet::GetCell(Position pos)
{
    if (!pos.IsValid())
    {
        throw InvalidPositionException("GetCell. Invalid position");
    }

    auto it = cells_.find(pos);
    if (it == cells_.end() || !it->second)
    {
        // Автоматическое создание пустой ячейки при обращении к несуществующей для неконстантной реализации метода GetCell
        // Sheet *self = const_cast<Sheet *>(this);
        // self->cells_[pos] = std::make_unique<Cell>(*self);
        // return self->cells_[pos].get();
        return nullptr;
    }

    return it->second.get();
}

void Sheet::ClearCell(Position pos)
{
    if (!pos.IsValid())
    {
        throw InvalidPositionException("ClearCell. Invalid position");
    }

    // TODO erase если нет формульных ссылок на данную ячейку и сброс в EmptyCell если ссылки есть
    cells_.erase(pos);
}

Size Sheet::GetPrintableSize() const
{
    if (cells_.empty())
    {
        return {0, 0};
    }

    int max_row = 0;
    int max_col = 0;

    for (const auto &pair : cells_)
    {
        const Position &pos = pair.first;
        const std::unique_ptr<Cell> &cell = pair.second;

        if (cell)
        { // Проверяем, что ячейка существует
            max_row = std::max(max_row, pos.row);
            max_col = std::max(max_col, pos.col);
        }
    }

    return {max_row + 1, max_col + 1};
}

void Sheet::PrintValues(std::ostream &output) const
{
    Size size = GetPrintableSize();

    for (int row = 0; row < size.rows; ++row)
    {
        for (int col = 0; col < size.cols; ++col)
        {
            if (col > 0)
            {
                output << '\t';
            }

            Position pos{row, col};
            const CellInterface *cell = GetCell(pos);

            if (cell)
            {
                std::visit([&output](const auto &value)
                           { output << value; }, cell->GetValue());
            }
        }
        output << '\n';
    }
}

void Sheet::PrintTexts(std::ostream &output) const
{
    Size size = GetPrintableSize();

    for (int row = 0; row < size.rows; ++row)
    {
        for (int col = 0; col < size.cols; ++col)
        {
            if (col > 0)
            {
                output << '\t';
            }

            Position pos{row, col};
            const CellInterface *cell = GetCell(pos);

            if (cell)
            {
                output << cell->GetText();
            }
        }
        output << '\n';
    }
}

std::unique_ptr<SheetInterface> CreateSheet()
{
    return std::make_unique<Sheet>();
}