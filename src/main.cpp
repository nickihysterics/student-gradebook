#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include "storage.hpp"
#include "ui.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int run(int argc, char** argv) {
  DataStore data;
#ifdef _WIN32
  // Переключаем консоль на UTF-8, чтобы корректно отображать кириллицу.
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
#endif
  bool demo = false;
  bool seed = false;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      std::cout
          << "CPP Gradebook 1.1.0 — учебный электронный журнал\n"
             "Usage: cpp-gradebook [--demo | --seed-demo] [--data-dir PATH] [--export-dir PATH]\n"
             "  --demo        Показать отчёты на вымышленных данных без записи файлов\n"
             "  --seed-demo   Заполнить пустой журнал демонстрационными данными и выйти\n"
             "  --data-dir    Каталог SQLite (по умолчанию data)\n"
             "  --export-dir  Каталог CSV (по умолчанию exports)\n"
             "  --version     Версия приложения\n";
      return 0;
    } else if (arg == "--version") {
      std::cout << "cpp-gradebook 1.1.0\n";
      return 0;
    } else if (arg == "--demo")
      demo = true;
    else if (arg == "--seed-demo")
      seed = true;
    else if (arg == "--data-dir" || arg == "--export-dir") {
      if (++i == argc || std::string(argv[i]).empty() || std::string(argv[i]).rfind("--", 0) == 0)
        throw std::runtime_error("После " + arg + " укажите путь.");
      (arg == "--data-dir" ? kDataDir : kExportDir) = argv[i];
    } else
      throw std::runtime_error("Неизвестный аргумент: " + arg + ". Используйте --help.");
  }
  if (demo && seed)
    throw std::runtime_error("Используйте --demo и --seed-demo отдельно.");
  if (demo) {
    data = demo_data();
    std::cout << "CPP Gradebook • демонстрация на вымышленных данных\n\n";
    print_students_simple(data);
    report_overall_averages(data);
    report_subject_averages(data);
    report_retakes(data);
    return 0;
  }
  ensure_storage_dirs();
  if (!load_data(data, db_path())) {
    std::cerr << "Журнал не открыт. Существующие данные не перезаписаны.\n";
    return 1;
  }
  if (seed) {
    if (!data.students.empty() || !data.groups.empty() || !data.subjects.empty() ||
        !data.grades.empty())
      throw std::runtime_error("Демонстрационные данные можно загрузить только в пустой журнал.");
    if (!save_data(demo_data(), db_path()))
      return 1;
    std::cout << "Демонстрационные данные сохранены в " << db_path() << ".\n";
    return 0;
  }
  std::cout << "CPP Gradebook • учебный электронный журнал\n"
            << "База: " << db_path() << "\n";
  while (true) {
    std::cout << "\n[Главное меню]\n"
              << "1) Студенты\n"
              << "2) Группы\n"
              << "3) Предметы\n"
              << "4) Оценки\n"
              << "5) Отчеты\n"
              << "6) Электронный журнал\n"
              << "7) Экспорт в CSV (Excel)\n"
              << "0) Выход\n";
    int choice = read_int("Выберите: ", 0, 7);
    switch (choice) {
      case 1:
        students_menu(data);
        break;
      case 2:
        groups_menu(data);
        break;
      case 3:
        subjects_menu(data);
        break;
      case 4:
        grades_menu(data);
        break;
      case 5:
        reports_menu(data);
        break;
      case 6:
        journal_menu(data);
        break;
      case 7:
        export_csv(data);
        break;
      case 0:
        if (save_data(data, db_path())) {
          std::cout << "Данные сохранены.\n";
        } else {
          std::cerr << "Не удалось сохранить данные.\n";
          return 1;
        }
        std::cout << "До свидания.\n";
        return 0;
      default:
        break;
    }
  }
}

int entry(int argc, char** argv) {
  try {
    return run(argc, argv);
  } catch (const InputClosed&) {
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
  }
}

#ifdef _WIN32
// Windows passes UTF-16 arguments; SQLite and the application use UTF-8.
int wmain(int argc, wchar_t** argv) {
  std::vector<std::string> arguments;
  std::vector<char*> pointers;
  for (int i = 0; i < argc; ++i) {
    int length = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
    if (length <= 0)
      return 1;
    std::string arg(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, arg.data(), length, nullptr, nullptr);
    arguments.push_back(std::move(arg));
  }
  for (auto& arg : arguments)
    pointers.push_back(arg.data());
  return entry(argc, pointers.data());
}
#else
int main(int argc, char** argv) {
  return entry(argc, argv);
}
#endif
