#include "cell.h"
#include "common.h"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <optional>

Cell::Cell(SheetInterface &sheet) : impl_(std::make_unique<EmptyImpl>()), sheet_(sheet) {};
Cell::~Cell() = default;

void Cell::Set(std::string text)
{

  if (text.empty())
  {
    impl_ = std::make_unique<EmptyImpl>();
    return;
  }

  if (text.size() >= 2 && text.at(0) == FORMULA_SIGN)
  {
    // хранит временное новое значение impl_ с целью его проверки на  циклические зависимости
    // если новое значение пройдёт проверку, то impl_ будет обновлен
    std::unique_ptr<Cell::FormulaImpl> temp_impl = std::make_unique<FormulaImpl>(std::move(text), sheet_);

    std::vector<Position> referenced_cells = temp_impl->GetReferencedCells();

    if (!referenced_cells.empty())
    {

      // Создаём ячейки, указанные в формуле если их нет
      for (Position referenced_cell : referenced_cells)
      {
        if (!sheet_.GetCell(referenced_cell))
        {
          sheet_.SetCell(referenced_cell, "");
        }
      }

      // проверка на наличие циклической зависимости
      std::vector<const CellInterface *> current_route_nodes; // узлы текущего пути обхода дерева
      std::vector<const CellInterface *> nodes_to_explore;    // стек узлов, выявленных при обходе дерева, которые необходимо дообследовать

      const CellInterface *current_node_to_explore;

      current_route_nodes.push_back(this);

      // проверяем, что среди дочерних нет самого узла, т.е. формула узла не содержит ссылок на сам узел
      for (Position referenced_cell : referenced_cells)
      {
        if (sheet_.GetCell(referenced_cell) == this)
        {
          throw CircularDependencyException("Cycle detected");
        };

        nodes_to_explore.push_back(sheet_.GetCell(referenced_cell));
      }

      // пока не дойдём до узла -- корня дерева
      while (nodes_to_explore.size())
      {
        current_node_to_explore = nodes_to_explore.back();

        // если мы исследуем узел на пути от которого ответвления уже были обойдены, то пропускаем его и убираем его из пути обхода
        if (current_node_to_explore == current_route_nodes.back())
        {
          current_route_nodes.pop_back();
          nodes_to_explore.pop_back();
          continue;
        }

        // если в текущей ветке пути есть узел равный исследуемому, то значит, что найдена петля пути
        if (std::find(current_route_nodes.begin(), current_route_nodes.end(), current_node_to_explore) != current_route_nodes.end())
        {
          throw CircularDependencyException("Cycle detected");
        };

        std::vector<Position> node_to_explore_referenced_cells = current_node_to_explore->GetReferencedCells();

        // если от текущего узла нет ответвлений,
        // то это крайний узел текущего ответвления. забираем его из очереди и переходим к следующему.
        if (node_to_explore_referenced_cells.empty())
        {
          nodes_to_explore.pop_back();
        }
        else
        {
          // если от текущего есть ответвления, то добавляем его в качестве узла пути
          current_route_nodes.push_back(current_node_to_explore);

          for (Position referenced_cell : node_to_explore_referenced_cells)
          {
            nodes_to_explore.push_back(sheet_.GetCell(referenced_cell));
          }
        }
      }
      // конец проверки на циклические зависимости
    }

    // обновляем зависимости
    for (Cell *referenced_cell : cell_references_)
    {
      referenced_cell->cell_dependencies_.erase(this);
    }
    cell_references_.clear();
    for (const Position &new_reference_cell_position : temp_impl->GetReferencedCells())
    {
      Cell *new_reference_cell = dynamic_cast<Cell *>(sheet_.GetCell(new_reference_cell_position));

      if (!new_reference_cell)
      {
        sheet_.SetCell(new_reference_cell_position, "");
      }

      cell_references_.insert(new_reference_cell);
      new_reference_cell->cell_dependencies_.insert(this);
    }

    // Инвалидируем кеш в зависимых ячейках
    InvalidateCache();
    temp_impl->value_ = std::nullopt;

    impl_ = std::move(temp_impl);
    return;
  }

  // Инвалидируем кеш в зависимых ячейках
  InvalidateCache();

  // если text не пустое и не формула, то impl_ есть TextImpl
  impl_ = std::make_unique<TextImpl>(std::move(text));
  return;
}

void Cell::Clear()
{
  // Инвалидируем кеш в зависимых ячейках
  InvalidateCache();
  impl_ = std::make_unique<EmptyImpl>();
}

Cell::Value Cell::GetValue() const { return impl_->GetValue(); }
std::string Cell::GetText() const { return impl_->GetText(); }

Cell::Value Cell::EmptyImpl::GetValue() const { return ""; }
std::string Cell::EmptyImpl::GetText() const { return ""; }

Cell::TextImpl::TextImpl(std::string text) : text_(std::move(text)) {}

Cell::Value Cell::TextImpl::GetValue() const
{
  if (text_.at(0) == ESCAPE_SIGN)
  {
    return text_.substr(1);
  }
  else
  {
    return text_;
  }
}

std::string Cell::TextImpl::GetText() const { return text_; }

Cell::FormulaImpl::FormulaImpl(std::string text, SheetInterface &sheet)
    : value_(std::nullopt), formula_ptr_(ParseFormula(text.substr(1))), sheet_(sheet) {};

CellInterface::Value Cell::FormulaImpl::GetValue() const
{
  auto helper = formula_ptr_->Evaluate(sheet_);

  if (value_ == std::nullopt)
  {
    if (std::holds_alternative<double>(helper))
    {
      value_ = std::get<double>(helper);
    }
    else
    {
      value_ = std::get<FormulaError>(helper);
    }
  }
  return value_.value();
}

std::vector<Position> Cell::FormulaImpl::GetReferencedCells() const { return formula_ptr_->GetReferencedCells(); }
std::vector<Position> Cell::GetReferencedCells() const { return impl_->GetReferencedCells(); }
std::string Cell::FormulaImpl::GetText() const { return FORMULA_SIGN + formula_ptr_->GetExpression(); }

void Cell::InvalidateCache()
{
  // Если это формула, инвалидируем кеш
  if (auto *formula_impl = dynamic_cast<FormulaImpl *>(impl_.get()))
  {
    formula_impl->value_ = std::nullopt;
  }

  // Рекурсивно инвалидируем кеш всех зависимых ячеек
  for (Cell *dependent_cell : cell_dependencies_)
  {
    dependent_cell->InvalidateCache();
  }
}