# C++ Spreadsheet

Реализация электронной таблицы (spreadsheet) на C++17 с поддержкой формул, парсингом выражений через ANTLR4 и кешированием вычислений.

## Возможности

- **Таблица произвольного размера** — до 16384 × 16384 ячеек (ограничение `Position::MAX_ROWS` / `MAX_COLS`)
- **Три типа ячеек:**
  - Пустая (`EmptyImpl`)
  - Текстовая (`TextImpl`)
  - Формула (`FormulaImpl`) — начинается с символа `=`
- **Формулы** — арифметические выражения с операциями `+`, `-`, `*`, `/`, скобками, унарными минусом/плюсом и ссылками на ячейки (`A1`, `B2`, `ZZ100`)
- **ANTLR4** — генерация лексера и парсера по грамматике [`Formula.g4`](src/Formula.g4)
- **Кеширование результатов** — значение формулы вычисляется один раз и кешируется; кеш инвалидируется при изменении зависимых ячеек
- **Обработка ошибок:**
  - `FormulaError` с категориями: `Ref` (некорректная ссылка), `Value` (нечисловое значение), `Arithmetic` (деление на ноль)
  - Циклические зависимости обнаруживаются и предотвращаются
- **Вывод таблицы:**
  - `PrintValues()` — вычисленные значения ячеек
  - `PrintTexts()` — исходные тексты ячеек (включая формулы)
- **Модульные тесты** — встроенный набор тестов в [`main.cpp`](src/main.cpp) с фреймворком [`test_runner_p.h`](src/test_runner_p.h)

## Требования

- Компилятор C++17 (GCC 9+, Clang 10+, MSVC 2019+)
- CMake 3.8+
- Java Runtime (для запуска ANTLR)
- ANTLR 4.13.2 (`antlr-4.13.2-complete.jar` в директории проекта)
- Библиотека ANTLR4 C++ Runtime (исходники в поддиректории `antlr4_runtime/`)

## Сборка

```bash
# Конфигурация
cmake -B build

# Сборка
cmake --build build

# Запуск
./build/spreadsheet
```

## Структура проекта

```
cpp-spreadsheet/
├── src/
│   ├── CMakeLists.txt          # Конфигурация сборки
│   ├── FindANTLR.cmake         # CMake-модуль для поиска и запуска ANTLR
│   ├── Formula.g4              # ANTLR-грамматика формул
│   ├── common.h                # Position, Size, FormulaError, CellInterface, SheetInterface
│   ├── cell.h / cell.cpp       # Класс Cell (EmptyImpl, TextImpl, FormulaImpl)
│   ├── formula.h / formula.cpp # FormulaInterface и ParseFormula()
│   ├── FormulaAST.h / .cpp     # AST формул, Execute(), PrintFormula()
│   ├── sheet.h / sheet.cpp     # Класс Sheet — основная таблица
│   ├── structures.cpp          # Реализация Position, Size, FormulaError
│   ├── test_runner_p.h         # Фреймворк для модульных тестов
│   └── main.cpp                # Точка входа и набор тестов
├── antlr4_runtime/             # ANTLR4 C++ Runtime (исходники)
├── antlr-4.13.2-complete.jar   # ANTLR4 Java-инструмент
└── README.md
```

## Использование

```cpp
#include "sheet.h"
#include "cell.h"

Sheet sheet;

// Установка значений ячеек
sheet.SetCell(Position::FromString("A1"), "10");
sheet.SetCell(Position::FromString("B1"), "=A1*2+5");
sheet.SetCell(Position::FromString("C1"), "Hello");

// Чтение значений
const CellInterface* cell = sheet.GetCell(Position::FromString("B1"));
CellInterface::Value val = cell->GetValue();  // 25.0 (double)
std::string text = cell->GetText();           // "=A1*2+5"

// Вывод всей таблицы
sheet.PrintValues(std::cout);
sheet.PrintTexts(std::cout);
```

## Формулы

Формула — это текст, начинающийся с `=`. Поддерживаются:

| Пример | Результат |
|--------|-----------|
| `=10+20` | `30` |
| `=A1*2` | Удвоенное значение ячейки A1 |
| `=(A1+B2)/C3` | Арифметика со скобками |
| `=-A1` | Унарный минус |
| `=2.5*(3+1)` | Числа с плавающей точкой |

Если ячейка, на которую ссылается формула, пуста или содержит нечисловой текст, возвращается `FormulaError::Value`.
