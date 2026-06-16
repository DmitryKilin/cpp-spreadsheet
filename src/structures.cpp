#include "common.h"

#include <cctype>
#include <sstream>
#include <algorithm>
#include <cmath>

const int LETTERS = 26;
// const int MAX_POSITION_LENGTH = 17;
// const int MAX_POS_LETTER_COUNT = 3;
const int MAX_COL_COUNT = 16384;
const int MAX_ROW_COUNT = 16384;

const Position Position::NONE = {-1, -1};

bool Position::operator==(const Position rhs) const
{
  return row == rhs.row && col == rhs.col;
}

bool Position::operator<(const Position rhs) const
{
  return row < rhs.row || (row == rhs.row && col < rhs.col);
}

bool Position::IsValid() const
{
  return (row >= 0 && col >= 0) && (row < static_cast<int>(MAX_ROWS) && col < static_cast<int>(MAX_COLS));
}

std::string Position::ToString() const
{
  // Проверка валидности позиции
  if (!IsValid())
  {
    return "";
  }

  // Преобразование номера столбца в буквенное обозначение
  std::string column_letters;
  int column = col;

  // Вычисляем буквенное представление столбца
  // Система счисления с основанием 26, но с 1-базированной индексацией
  while (column >= 0)
  {
    // Определяем символ для текущего разряда
    // Из-за 1-базированной системы нужно корректировать индекс
    int remainder = column % LETTERS;
    char letter = static_cast<char>('A' + remainder);
    column_letters.insert(column_letters.begin(), letter);
    column = column / LETTERS - 1;
  }

  // Формируем результат: буквенная часть + номер строки (1-базированная)
  return column_letters + std::to_string(static_cast<long long>(row) + 1);
}

Position Position::FromString(std::string_view str)
{
  // Проверка на пустую строку
  if (str.empty())
  {
    return NONE;
  }

  // Поиск первой цифры в строке
  auto it = std::find_if(str.begin(), str.end(), [](char ch)
                         { return std::isdigit(ch); });

  // Если цифра не найдена или это первая позиция (нет буквенной части)
  if (it == str.end() || it == str.begin())
  {
    return NONE;
  }

  // Разделение на буквенную и числовую части
  std::string_view letters = str.substr(0, static_cast<std::string_view::size_type>(std::distance(str.begin(), it)));
  std::string_view digits = str.substr(static_cast<std::string_view::size_type>(std::distance(str.begin(), it)));

  // Проверка на ведущий ноль в числовом представлении
  if (digits[0] == '0')
  {
    return NONE;
  }

  // Преобразование буквенной части в номер столбца
  int col = 0;
  for (std::string_view::size_type i = 0; i < letters.size(); ++i)
  {
    char ch = letters[i];
    // Проверка на допустимые символы (только заглавные латинские буквы)
    if (ch < 'A' || ch > 'Z')
    {
      return NONE;
    }
    // Проверка на переполнение
    if (col > (MAX_COL_COUNT - (ch - 'A' + 1)) / LETTERS)
    {
      return NONE;
    }

    // Вычисление номера столбца по системе счисления с основанием 26
    // С 1-базированной системой: A=1, B=2, ..., Z=26, AA=27, ...
    col = col * LETTERS + (ch - 'A' + 1);
  }
  --col; // Корректировка с 1-базированного на 0-базированное представление

  // Преобразование числовой части в номер строки
  int row = 0;
  constexpr int BASE = 10;
  for (char digit : digits)
  {
    // Проверка на допустимые символы (только цифры)
    if (digit < '0' || digit > '9')
    {
      return NONE;
    }
    // Проверка на переполнение
    if (row > (MAX_ROW_COUNT - (digit - '0')) / BASE)
    {
      return NONE;
    }

    row = row * BASE + (digit - '0');
  }
  --row; // Корректировка с 1-базированного на 0-базированное представление

  return {row, col};
}

bool Size::operator==(Size rhs) const
{
  return rows == rhs.rows && cols == rhs.cols;
};